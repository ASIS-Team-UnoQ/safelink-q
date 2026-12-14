"""Process-wide shared state for main loop + Flask."""

from __future__ import annotations

from typing import Any

SHARED: dict[str, Any] = {
    "jpeg": None,
    "level": "CLEAR",
    "raw_level": "CLEAR",
    "link_lost": True,
    "logger": None,
    # Latest person boxes [x1, y1, x2, y2] in frame pixels, for the web overlay
    "boxes": [],
    "frame_size": [320, 240],
    "lanes": {},
}
