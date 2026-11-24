"""Fixed lane overlay: person box × bands → warn level."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Iterable, Sequence

from config import LaneBands


@dataclass(frozen=True)
class Box:
    """Pixel box; y grows downward (OpenCV)."""

    x1: float
    y1: float
    x2: float
    y2: float

    @property
    def bottom(self) -> float:
        return max(self.y1, self.y2)


_SEVERITY = {"CLEAR": 0, "YELLOW": 1, "ORANGE": 2, "RED": 3}


def level_for_y_from_bottom(y_from_bottom_frac: float, bands: LaneBands) -> str:
    if y_from_bottom_frac <= bands.red_max:
        return "RED"
    if y_from_bottom_frac <= bands.orange_max:
        return "ORANGE"
    if y_from_bottom_frac <= bands.yellow_max:
        return "YELLOW"
    return "CLEAR"


def box_level(box: Box, frame_h: int, bands: LaneBands | None = None) -> str:
    """Map box bottom edge to lane. OpenCV y=0 top; bottom of frame = RED."""
    bands = bands or LaneBands()
    if frame_h <= 0:
        return "CLEAR"
    frac_from_bottom = max(0.0, min(1.0, (frame_h - 1 - box.bottom) / float(frame_h)))
    return level_for_y_from_bottom(frac_from_bottom, bands)


def highest_level(levels: Iterable[str]) -> str:
    best = "CLEAR"
    for lv in levels:
        if _SEVERITY.get(lv, 0) > _SEVERITY[best]:
            best = lv
    return best


def boxes_to_level(
    boxes: Sequence[Box],
    frame_h: int,
    bands: LaneBands | None = None,
) -> str:
    if not boxes:
        return "CLEAR"
    return highest_level(box_level(b, frame_h, bands) for b in boxes)
