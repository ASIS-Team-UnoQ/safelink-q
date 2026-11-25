#!/usr/bin/env python3
"""Stdlib asserts for fixed lane geometry (no pytest).

Usage (from linux/):
  python -m tools.test_zones
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from config import LaneBands
from zones import Box, box_level, boxes_to_level


def main() -> int:
    bands = LaneBands()
    h = 240

    assert boxes_to_level([], h, bands) == "CLEAR"

    # Bottom → RED (frac from bottom ≈ 0)
    assert boxes_to_level([Box(0, 200, 50, 235)], h, bands) == "RED"
    assert box_level(Box(0, 200, 50, 235), h, bands) == "RED"

    # ~30% from bottom → ORANGE (25–45%)
    # bottom y = h-1 - 0.30*h ≈ 167
    assert boxes_to_level([Box(0, 140, 50, 167)], h, bands) == "ORANGE"

    # ~55% from bottom → YELLOW (45–70%)
    # bottom y = h-1 - 0.55*h ≈ 107
    assert boxes_to_level([Box(0, 80, 50, 107)], h, bands) == "YELLOW"

    # ~85% from bottom → CLEAR
    # bottom y = h-1 - 0.85*h ≈ 35
    assert boxes_to_level([Box(0, 10, 50, 35)], h, bands) == "CLEAR"

    # Highest severity wins
    assert (
        boxes_to_level(
            [Box(0, 10, 50, 35), Box(0, 200, 50, 235)],
            h,
            bands,
        )
        == "RED"
    )

    print("zones OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
