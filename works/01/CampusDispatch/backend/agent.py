"""OpenAI-compatible function-calling loop with a deterministic mock path."""

from __future__ import annotations

import json
from datetime import date
from typing import Any

from openai import OpenAI

from backend import config, mock_llm
from backend.tools import dispatch, validate_intent

TOOLS = [
    {
        "type": "function",
        "function": {
            "name": "parse_dispatch_intent",
            "description": (
                "从用户话中提取派单里程和北京时间窗口。只提取，不派单。"
                "缺少字段时传已知字段，让代码返回校验错误。"
            ),
            "parameters": {
                "type": "object",
                "properties": {
                    "distance_km": {"type": "number", "description": "跑步里程，单位公里"},
                    "window_start": {"type": "string", "description": "开始时间 HH:MM"},
                    "window_end": {"type": "string", "description": "结束时间 HH:MM"},
                },
                "additionalProperties": False,
            },
        },
    },
    {
        "type": "function",
        "function": {
            "name": "execute_dispatch",
            "description": "参数校验通过后执行确定性计价、冲突检测和贪心匹配。",
            "parameters": {
                "type": "object",
                "properties": {
                    "distance_km": {"type": "number"},
                    "window_start": {"type": "string", "description": "HH:MM"},
                    "window_end": {"type": "string", "description": "HH:MM"},
                },
                "required": ["distance_km", "window_start", "window_end"],
                "additionalProperties": False,
            },
        },
    },
]

SYSTEM_PROMPT = """
你是 CampusDispatch 校园跑腿派单助手。今天是 {today}。
规则：
1. 先用 parse_dispatch_intent 提取里程和时间，再说是否需要用户补充。
2. 只有 parse 返回 ok=true，才能调用 execute_dispatch。
3. 价格、冲突、跑手选择只能引用工具 JSON，禁止自行计算或编造。
4. 工具返回缺字段时，用一句自然语言追问，不要假装已经派单。
5. 最终回复简洁地说明跑手、时间段和报价；没有跑手时引用建议时间。
6. 用户语言为中文时用中文回复。不要输出工具调用过程，trace 由后端记录。
""".strip()


def _trace(stage: str, title: str, detail: Any) -> dict:
    if not isinstance(detail, str):
        detail = json.dumps(detail, ensure_ascii=False, indent=2)
    return {"stage": stage, "title": title, "detail": detail}


def _safe_history(history: list[dict]) -> list[dict]:
    safe = []
    for item in history[-12:]:
        role = item.get("role")
        content = item.get("content")
        if role in {"user", "assistant"} and isinstance(content, str) and content.strip():
            safe.append({"role": role, "content": content.strip()})
    return safe


def _run_tool(name: str, arguments: dict) -> dict:
    if name == "parse_dispatch_intent":
        intent, errors = validate_intent(
            arguments.get("distance_km"),
            arguments.get("window_start"),
            arguments.get("window_end"),
        )
        if errors:
            return {"ok": False, "errors": errors}
        return {"ok": True, "intent": intent}
    if name == "execute_dispatch":
        return dispatch(
            arguments.get("distance_km"),
            arguments.get("window_start"),
            arguments.get("window_end"),
        )
    return {"ok": False, "error": f"未知工具：{name}"}


def _grounded_reply(reply: str, result: dict) -> str:
    """Reject model copy that omits or contradicts key tool-derived fields."""
    if not result:
        return reply
    if result.get("status") == "matched":
        runner = result.get("runner", {})
        window = result.get("window", {})
        expected = [
            f"{result.get('price', 0):.2f}",
            str(runner.get("name", "")),
            str(window.get("start", "")),
            str(window.get("end", "")),
        ]
        if all(value and value in reply for value in expected):
            return reply
    elif result.get("status") == "no_available_runner":
        window = result.get("window", {})
        expected = [
            str(window.get("start", "")),
            str(window.get("end", "")),
            f"{result.get('price', 0):.2f}",
        ]
        if all(value and value in reply for value in expected):
            return reply
    return mock_llm.compose_reply(result)


def _run_mock(message: str, history: list[dict]) -> dict:
    trace = []
    extracted = mock_llm.extract_intent(message, history)
    _trace_detail = extracted or {"note": "未识别到里程或时间"}
    trace.append(_trace("intent", "识别派单意图", _trace_detail))
    trace.append(
        _trace(
            "tool_call",
            "parse_dispatch_intent",
            {"arguments": extracted, "mode": "mock"},
        )
    )
    parsed = _run_tool("parse_dispatch_intent", extracted)
    trace.append(_trace("tool_result", "参数校验结果", parsed))

    if not parsed["ok"]:
        reply = mock_llm.clarification_reply(parsed["errors"])
        trace.append(_trace("reply", "生成追问", reply))
        return {"reply": reply, "trace": trace, "order": None}

    intent = parsed["intent"]
    execute_args = {
        "distance_km": intent["distance_km"],
        "window_start": intent["window_start"],
        "window_end": intent["window_end"],
    }
    trace.append(
        _trace(
            "tool_call",
            "execute_dispatch",
            {"arguments": execute_args, "mode": "mock"},
        )
    )
    result = _run_tool("execute_dispatch", execute_args)
    trace.append(_trace("tool_result", "确定性派单结果", result))
    reply = mock_llm.compose_reply(result)
    trace.append(_trace("reply", "生成派单反馈", reply))
    return {"reply": reply, "trace": trace, "order": result}


def _run_llm(message: str, history: list[dict]) -> dict:
    client = OpenAI(api_key=config.API_KEY, base_url=config.BASE_URL)
    messages = [
        {"role": "system", "content": SYSTEM_PROMPT.format(today=date.today())}
    ] + _safe_history(history)
    messages.append({"role": "user", "content": message})
    trace = []
    parsed_ok = False
    order = None

    for _ in range(6):
        response = client.chat.completions.create(
            model=config.MODEL,
            messages=messages,
            tools=TOOLS,
            tool_choice="auto",
            temperature=0,
        )
        assistant = response.choices[0].message
        tool_calls = assistant.tool_calls or []

        if not tool_calls:
            reply = (assistant.content or "").strip() or "我暂时没有生成有效回复。"
            reply = _grounded_reply(reply, order) if order else reply
            trace.append(_trace("reply", "生成自然语言反馈", reply))
            return {"reply": reply, "trace": trace, "order": order}

        assistant_message = {"role": "assistant", "content": assistant.content or ""}
        assistant_message["tool_calls"] = [
            {
                "id": call.id,
                "type": "function",
                "function": {
                    "name": call.function.name,
                    "arguments": call.function.arguments,
                },
            }
            for call in tool_calls
        ]
        messages.append(assistant_message)

        for call in tool_calls:
            name = call.function.name
            try:
                arguments = json.loads(call.function.arguments or "{}")
            except json.JSONDecodeError:
                arguments = {}
                result = {"ok": False, "error": "工具参数不是合法 JSON"}
            else:
                if name == "parse_dispatch_intent":
                    trace.append(
                        _trace("intent", "识别派单意图", {"arguments": arguments})
                    )
                if name == "execute_dispatch" and not parsed_ok:
                    result = {
                        "ok": False,
                        "error": "请先调用 parse_dispatch_intent 完成参数校验",
                    }
                else:
                    result = _run_tool(name, arguments)

            if name == "parse_dispatch_intent" and result.get("ok"):
                parsed_ok = True
            if name == "execute_dispatch":
                order = result
            trace.append(
                _trace(
                    "tool_call",
                    name,
                    {"arguments": arguments, "provider": "deepseek"},
                )
            )
            trace.append(_trace("tool_result", f"{name} 返回", result))
            messages.append(
                {
                    "role": "tool",
                    "tool_call_id": call.id,
                    "content": json.dumps(result, ensure_ascii=False),
                }
            )

    reply = mock_llm.compose_reply(order) if order else "处理步骤过多，请补充信息后重试。"
    trace.append(_trace("reply", "回退到确定性回复", reply))
    return {"reply": reply, "trace": trace, "order": order}


def run_agent(message: str, history: list[dict]) -> dict:
    if config.MOCK_MODE:
        return _run_mock(message, history)
    return _run_llm(message, history)
