#!/usr/bin/env python3
"""Stdlib asserts for fixed lane geometry (no pytest).

Usage (from linux/):
  python -m tools.test_zones
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import os

from config import LaneBands, lanes_from_env
from level_filter import LevelFilter
from zones import Box, box_level, boxes_to_level


def _test_lanes_env() -> None:
    saved = {k: os.environ.get(k) for k in ("LANE_RED_MAX", "LANE_ORANGE_MAX", "LANE_YELLOW_MAX")}
    try:
        os.environ["LANE_RED_MAX"] = "0.10"
        os.environ["LANE_ORANGE_MAX"] = "0.30"
        os.environ["LANE_YELLOW_MAX"] = "0.50"
        bands = lanes_from_env()
        assert bands == LaneBands(0.10, 0.30, 0.50)
        # ~20% from bottom is ORANGE with these bands (RED with defaults)
        assert boxes_to_level([Box(0, 150, 50, 191)], 240, bands) == "ORANGE"

        os.environ["LANE_ORANGE_MAX"] = "0.05"
        try:
            lanes_from_env()
        except ValueError:
            pass
        else:
            raise AssertionError("unordered lanes must raise")
    finally:
        for k, v in saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def _test_level_filter() -> None:
    f = LevelFilter(raise_frames=2, clear_frames=3)

    # One-frame flicker is ignored
    assert f.update("RED") == "CLEAR"
    assert f.update("CLEAR") == "CLEAR"

    # Two frames raise
    assert f.update("RED") == "CLEAR"
    assert f.update("RED") == "RED"

    # Clearing needs three frames; a RED frame restarts the count
    assert f.update("CLEAR") == "RED"
    assert f.update("CLEAR") == "RED"
    assert f.update("RED") == "RED"
    assert f.update("CLEAR") == "RED"
    assert f.update("CLEAR") == "RED"
    assert f.update("CLEAR") == "CLEAR"

    # Mixed rising streak only goes as high as every frame agrees
    assert f.update("RED") == "CLEAR"
    assert f.update("YELLOW") == "YELLOW"

    # Mixed clearing streak stops at the highest lower level seen
    f.reset("RED")
    f.update("CLEAR")
    f.update("ORANGE")
    assert f.update("CLEAR") == "ORANGE"

    f.reset()
    assert f.level == "CLEAR"


def main() -> int:
    _test_lanes_env()
    _test_level_filter()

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

    print("zones OK · lanes env OK · level filter OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
