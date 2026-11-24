"""JSONL event logger."""

from __future__ import annotations

import json
import threading
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Optional


class EventLogger:
    def __init__(self, path: str = "logs/events.jsonl", maxlen: int = 200) -> None:
        self.path = Path(path)
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self._lock = threading.Lock()
        self._recent: list[dict[str, Any]] = []
        self._maxlen = maxlen

    def log(
        self,
        source: str,
        level: str,
        zone: int = 0,
        detail: Optional[str] = None,
        **extra: Any,
    ) -> dict[str, Any]:
        evt = {
            "ts": datetime.now(timezone.utc).isoformat(),
            "source": source,
            "level": level,
            "zone": zone,
        }
        if detail:
            evt["detail"] = detail
        evt.update(extra)
        line = json.dumps(evt, ensure_ascii=False)
        with self._lock:
            with self.path.open("a", encoding="utf-8") as f:
                f.write(line + "\n")
            self._recent.append(evt)
            if len(self._recent) > self._maxlen:
                self._recent = self._recent[-self._maxlen :]
        return evt

    def recent(self, n: int = 50) -> list[dict[str, Any]]:
        with self._lock:
            return list(self._recent[-n:])
