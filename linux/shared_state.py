"""Process-wide shared state for main loop + Flask."""

from __future__ import annotations

from typing import Any

SHARED: dict[str, Any] = {
    "jpeg": None,
    "level": "CLEAR",
    "link_lost": True,
    "logger": None,
}
