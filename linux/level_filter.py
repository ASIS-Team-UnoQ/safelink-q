"""Frame hysteresis for warn levels: raise fast, clear slow, ignore one-frame flicker."""

from __future__ import annotations

from zones import SEVERITY

_BY_RANK = {rank: level for level, rank in SEVERITY.items()}


class LevelFilter:
    def __init__(self, raise_frames: int = 2, clear_frames: int = 6) -> None:
        self.raise_frames = max(1, raise_frames)
        self.clear_frames = max(1, clear_frames)
        self.level = "CLEAR"
        self._direction = 0
        self._count = 0
        self._target_rank = 0

    def reset(self, level: str = "CLEAR") -> None:
        self.level = level
        self._direction = 0
        self._count = 0

    def update(self, raw: str) -> str:
        """Feed one frame's level; returns the stable level."""
        cur = SEVERITY[self.level]
        new = SEVERITY.get(raw, 0)
        direction = (new > cur) - (new < cur)
        if direction == 0:
            self._direction = 0
            self._count = 0
            return self.level

        if direction != self._direction:
            self._direction = direction
            self._count = 0
            self._target_rank = new
        self._count += 1
        # Move only as far as every frame in the streak agrees: the lowest level
        # seen while rising, the highest while clearing.
        if direction > 0:
            self._target_rank = min(self._target_rank, new)
            needed = self.raise_frames
        else:
            self._target_rank = max(self._target_rank, new)
            needed = self.clear_frames

        if self._count >= needed:
            self.level = _BY_RANK[self._target_rank]
            self._direction = 0
            self._count = 0
        return self.level
