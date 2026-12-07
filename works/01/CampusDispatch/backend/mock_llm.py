"""Local fallback that mimics the function-calling decisions."""

from __future__ import annotations

import re

DISTANCE_RE = re.compile(r"(\d+(?:\.\d+)?)\s*(?:公里|千米|km)", re.IGNORECASE)
RANGE_RE = re.compile(
    r"(?:(?:上午|下午|晚上|早上|中午|傍晚)\s*)?"
    r"\d{1,2}\s*(?::\s*\d{1,2}|点(?:\s*\d{1,2}\s*分?|半)?)?"
    r"\s*(?:到|至|[-~—])\s*"
    r"(?:(?:上午|下午|晚上|早上|中午|傍晚)\s*)?"
    r"\d{1,2}\s*(?::\s*\d{1,2}|点(?:\s*\d{1,2}\s*分?|半)?)?"
)
TOKEN_RE = re.compile(
    r"^(上午|下午|晚上|早上|中午|傍晚)?\s*"
    r"(\d{1,2})\s*(?::\s*(\d{1,2})|点(?:\s*(\d{1,2})\s*分?|半)?)?$"
)


def _clock(token: str, inherited_period: str | None = None) -> tuple[int, str]:
    match = TOKEN_RE.fullmatch(token.strip())
    if not match:
        raise ValueError("无法识别时间")
    period = match.group(1) or inherited_period
    hour = int(match.group(2))
    minute = int(match.group(3) or match.group(4) or (30 if "半" in token else 0))
    if period in {"下午", "晚上", "傍晚"} and hour < 12:
        hour += 12
    if period == "中午" and hour < 11:
        hour += 12
    if hour > 23 or minute > 59:
        raise ValueError("时间超出范围")
    return hour * 60 + minute, period or ""


def _time_window(text: str) -> tuple[str, str] | None:
    match = RANGE_RE.search(text)
    if not match:
        return None
    parts = re.split(r"到|至|[-~—]", match.group(0))
    if len(parts) != 2:
        return None
    try:
        start, start_period = _clock(parts[0])
        end, end_period = _clock(parts[1])
        if not start_period and end_period:
            start, _ = _clock(parts[0], end_period)
        if start_period and not end_period:
            end, _ = _clock(parts[1], start_period)
        if end <= start:
            return None
    except ValueError:
        return None
    return f"{start // 60:02d}:{start % 60:02d}", f"{end // 60:02d}:{end % 60:02d}"


def _history_contents(history: list[dict], message: str) -> list[str]:
    contents = [
        str(item.get("content", ""))
        for item in history
        if item.get("role") == "user" and item.get("content")
    ]
    contents.append(message)
    return contents


def extract_intent(message: str, history: list[dict]) -> dict:
    """Extract fields from current and earlier user turns for clarification."""
    distance_km = None
    window = None
    for content in _history_contents(history, message):
        distance = DISTANCE_RE.search(content)
        if distance:
            distance_km = float(distance.group(1))
        parsed_window = _time_window(content)
        if parsed_window:
            window = parsed_window

    result = {}
    if distance_km is not None:
        result["distance_km"] = distance_km
    if window:
        result["window_start"], result["window_end"] = window
    return result


def clarification_reply(errors: dict) -> str:
    fields = set(errors)
    if {"distance_km", "window_start", "window_end"} & fields == {
        "distance_km",
        "window_start",
        "window_end",
    }:
        return "还需要告诉我派单里程和期望时间段，例如“3 公里，晚上 7 点到 8 点半”。"
    if "distance_km" in fields:
        return "时间段已收到，请再补充本次需要跑多少公里。"
    if "window_start" in fields or "window_end" in fields:
        return "里程已收到，请再补充期望时间段，例如“晚上 7 点到 8 点半”。"
    return next(iter(errors.values()))


def compose_reply(result: dict) -> str:
    """Create grounded fallback copy from tool JSON only."""
    window = result.get("window", {})
    if result.get("status") == "matched":
        runner = result["runner"]
        return (
            f"已为你匹配跑手{runner['name']}（{runner['id']}）。"
            f"本次 {result['distance_km']:g} 公里，"
            f"{window.get('start')}-{window.get('end')}，"
            f"报价 {result['price']:.2f} 元，已预留 {result['buffer_minutes']} 分钟缓冲。"
        )

    suggestions = result.get("suggestions", [])
    if suggestions:
        options = "、".join(
            f"{item['window_start']}-{item['window_end']}（{item['runner_name']}）"
            for item in suggestions[:2]
        )
        return (
            f"{window.get('start')}-{window.get('end')} 暂无可用跑手，"
            f"已检查 {len(result.get('rejected', []))} 名冲突跑手。"
            f"可尝试 {options}。"
        )
    return f"{window.get('start')}-{window.get('end')} 暂无可用跑手，请换一个时间段。"
