"""Deterministic pricing, conflict checks, and runner matching."""

from __future__ import annotations

import math
import re
from copy import deepcopy
from datetime import date

PRICE_PER_KM = 1.22
BUFFER_MINUTES = 15
TIME_PATTERN = re.compile(r"^([01]\d|2[0-3]):([0-5]\d)$")

RUNNERS = [
    {
        "id": "R01",
        "name": "周晨",
        "area": "东区操场",
        "assigned_orders": 1,
        "assigned_km": 3.5,
        "busy": [
            {"start": "18:30", "end": "19:30", "label": "田径队训练"},
            {"start": "21:00", "end": "22:00", "label": "晚间订单"},
        ],
    },
    {
        "id": "R02",
        "name": "林夏",
        "area": "图书馆北门",
        "assigned_orders": 0,
        "assigned_km": 0.0,
        "busy": [{"start": "17:00", "end": "18:45", "label": "课程安排"}],
    },
    {
        "id": "R03",
        "name": "陈北",
        "area": "南区宿舍",
        "assigned_orders": 3,
        "assigned_km": 9.5,
        "busy": [{"start": "17:30", "end": "19:00", "label": "社团值班"}],
    },
    {
        "id": "R04",
        "name": "许言",
        "area": "西区食堂",
        "assigned_orders": 1,
        "assigned_km": 2.4,
        "busy": [
            {"start": "17:00", "end": "18:45", "label": "晚课"},
            {"start": "19:30", "end": "20:30", "label": "已有订单"},
        ],
    },
    {
        "id": "R05",
        "name": "唐可",
        "area": "北区体育馆",
        "assigned_orders": 2,
        "assigned_km": 6.2,
        "busy": [
            {"start": "17:00", "end": "18:45", "label": "训练"},
            {"start": "20:00", "end": "21:00", "label": "已有订单"},
        ],
    },
    {
        "id": "R06",
        "name": "江屿",
        "area": "中心广场",
        "assigned_orders": 0,
        "assigned_km": 1.2,
        "busy": [{"start": "16:00", "end": "17:45", "label": "队内活动"}],
    },
]


def get_runners() -> list[dict]:
    """Return a copy so request handlers cannot mutate the pool."""
    return deepcopy(RUNNERS)


def parse_clock(value: str) -> int:
    match = TIME_PATTERN.fullmatch(value or "")
    if not match:
        raise ValueError("时间必须为 24 小时制 HH:MM")
    return int(match.group(1)) * 60 + int(match.group(2))


def format_clock(total_minutes: int) -> str:
    return f"{total_minutes // 60:02d}:{total_minutes % 60:02d}"


def validate_intent(
    distance_km: float | None,
    window_start: str | None,
    window_end: str | None,
) -> tuple[dict | None, dict]:
    """Validate and normalize the two fields shared by both tools."""
    errors: dict[str, str] = {}
    distance = None

    if distance_km is None or distance_km == "":
        errors["distance_km"] = "缺少派单里程"
    else:
        try:
            distance = float(distance_km)
            if not math.isfinite(distance) or distance <= 0:
                raise ValueError
            if distance > 100:
                errors["distance_km"] = "里程需大于 0 且不超过 100 公里"
        except (TypeError, ValueError):
            errors["distance_km"] = "里程必须是大于 0 的数字"

    start_minute = end_minute = None
    if not window_start:
        errors["window_start"] = "缺少期望开始时间"
    else:
        try:
            start_minute = parse_clock(str(window_start))
        except ValueError:
            errors["window_start"] = "开始时间必须是 24 小时制 HH:MM"

    if not window_end:
        errors["window_end"] = "缺少期望结束时间"
    else:
        try:
            end_minute = parse_clock(str(window_end))
        except ValueError:
            errors["window_end"] = "结束时间必须是 24 小时制 HH:MM"

    if start_minute is not None and end_minute is not None:
        if start_minute >= end_minute:
            errors["window_end"] = "结束时间必须晚于开始时间"

    if errors:
        return None, errors

    return {
        "distance_km": distance,
        "window_start": format_clock(start_minute),
        "window_end": format_clock(end_minute),
        "date": date.today().isoformat(),
    }, {}


def _has_conflict(runner: dict, start: int, end: int) -> list[dict]:
    conflicts = []
    for busy in runner["busy"]:
        busy_start = parse_clock(busy["start"]) - BUFFER_MINUTES
        busy_end = parse_clock(busy["end"]) + BUFFER_MINUTES
        if start < busy_end and end > busy_start:
            conflicts.append(busy)
    return conflicts


def _suggestions(duration: int, start: int) -> list[dict]:
    suggestions = []
    latest_start = 24 * 60 - duration
    for candidate in range(start + BUFFER_MINUTES, min(start + 360, latest_start) + 1, 15):
        end = candidate + duration
        available = [r for r in RUNNERS if not _has_conflict(r, candidate, end)]
        if not available:
            continue
        available.sort(
            key=lambda r: (r["assigned_orders"], r["assigned_km"], r["id"])
        )
        suggestions.append(
            {
                "window_start": format_clock(candidate),
                "window_end": format_clock(end),
                "runner_id": available[0]["id"],
                "runner_name": available[0]["name"],
            }
        )
        if len(suggestions) == 3:
            break
    return suggestions


def dispatch(distance_km: float, window_start: str, window_end: str) -> dict:
    """Run the deterministic dispatch pipeline and return structured JSON."""
    intent, errors = validate_intent(distance_km, window_start, window_end)
    if errors:
        return {"status": "invalid_request", "errors": errors}

    start = parse_clock(intent["window_start"])
    end = parse_clock(intent["window_end"])
    candidates = []
    rejected = []
    for runner in RUNNERS:
        conflicts = _has_conflict(runner, start, end)
        if conflicts:
            rejected.append(
                {
                    "runner_id": runner["id"],
                    "runner_name": runner["name"],
                    "conflicts": [item["label"] for item in conflicts],
                }
            )
            continue
        candidates.append(runner)

    price = round(intent["distance_km"] * PRICE_PER_KM, 2)
    base = {
        "order_id": (
            f"CD-{date.today():%Y%m%d}-{intent['window_start'].replace(':', '')}"
        ),
        "date": intent["date"],
        "distance_km": intent["distance_km"],
        "window": {
            "start": intent["window_start"],
            "end": intent["window_end"],
        },
        "price": price,
        "currency": "CNY",
        "pricing": {
            "rate_per_km": PRICE_PER_KM,
            "formula": f"round({intent['distance_km']:.2f} * {PRICE_PER_KM}, 2)",
        },
        "buffer_minutes": BUFFER_MINUTES,
    }

    if not candidates:
        base.update(
            {
                "status": "no_available_runner",
                "rejected": rejected,
                "suggestions": _suggestions(end - start, start),
            }
        )
        return base

    candidates.sort(
        key=lambda r: (r["assigned_orders"], r["assigned_km"], r["id"])
    )
    selected = candidates[0]
    base.update(
        {
            "status": "matched",
            "runner": {
                "id": selected["id"],
                "name": selected["name"],
                "area": selected["area"],
                "assigned_orders": selected["assigned_orders"],
                "assigned_km": selected["assigned_km"],
            },
            "matched_by": "assigned_orders, assigned_km, runner_id",
            "checked_runners": len(RUNNERS),
        }
    )
    return base
