"""UDP 5006 WARN_* sender to ESP node."""

from __future__ import annotations

import socket
from typing import Optional

VALID = ("WARN_CLEAR", "WARN_YELLOW", "WARN_ORANGE", "WARN_RED")

_LEVEL_TO_CMD = {
    "CLEAR": "WARN_CLEAR",
    "YELLOW": "WARN_YELLOW",
    "ORANGE": "WARN_ORANGE",
    "RED": "WARN_RED",
}


class WarnSender:
    def __init__(self, esp_ip: str, port: int = 5006) -> None:
        self.esp_ip = esp_ip
        self.port = port
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._last: Optional[str] = None

    def close(self) -> None:
        self._sock.close()

    def send_raw(self, command: str) -> None:
        cmd = command.strip().upper()
        if cmd not in VALID:
            raise ValueError(f"invalid WARN command: {command}")
        self._sock.sendto(cmd.encode("ascii"), (self.esp_ip, self.port))
        self._last = cmd

    def send_level(self, level: str, only_if_changed: bool = True) -> None:
        key = level.strip().upper()
        cmd = _LEVEL_TO_CMD.get(key)
        if cmd is None:
            raise ValueError(f"invalid level: {level}")
        if only_if_changed and cmd == self._last:
            return
        self.send_raw(cmd)

    @property
    def last_command(self) -> Optional[str]:
        return self._last
