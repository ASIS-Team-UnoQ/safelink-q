"""Stub detector — returns a fake person box for integration demos."""

from __future__ import annotations

from typing import List

import numpy as np

from zones import Box


class StubDetector:
    """Places a box in the RED band (bottom) so WARN_RED fires without a model."""

    def __init__(self, band: str = "RED") -> None:
        self.band = band.upper()

    def detect(self, frame_bgr: np.ndarray) -> List[Box]:
        h, w = frame_bgr.shape[:2]
        # Bottom-centered box in requested band
        if self.band == "YELLOW":
            y2 = int(h * 0.40)
            y1 = int(h * 0.25)
        elif self.band == "ORANGE":
            y2 = int(h * 0.70)
            y1 = int(h * 0.55)
        else:  # RED / default
            y2 = h - 5
            y1 = int(h * 0.80)
        x1 = int(w * 0.35)
        x2 = int(w * 0.65)
        return [Box(x1, y1, x2, y2)]
