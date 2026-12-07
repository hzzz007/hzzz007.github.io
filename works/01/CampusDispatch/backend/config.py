"""Environment-backed runtime configuration."""

from __future__ import annotations

import os
from pathlib import Path

from dotenv import load_dotenv

BASE_DIR = Path(__file__).resolve().parent
load_dotenv(BASE_DIR / ".env")
load_dotenv(BASE_DIR.parent / ".env")

DEEPSEEK_API_KEY = os.getenv("DEEPSEEK_API_KEY", "").strip()
OPENAI_API_KEY = os.getenv("OPENAI_API_KEY", "").strip()
API_KEY = DEEPSEEK_API_KEY or OPENAI_API_KEY

BASE_URL = (
    os.getenv("DEEPSEEK_BASE_URL")
    or os.getenv("OPENAI_BASE_URL")
    or "https://api.deepseek.com"
).rstrip("/")
MODEL = os.getenv("DEEPSEEK_MODEL", "deepseek-flash")
MOCK = os.getenv("MOCK", "0").lower() in {"1", "true", "yes", "on"}
MOCK_MODE = MOCK or not API_KEY
