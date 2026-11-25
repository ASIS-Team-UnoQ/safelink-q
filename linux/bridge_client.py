"""Arduino Router Bridge RPC client (Linux → MCU).

Talks MessagePack-RPC over Unix socket /var/run/arduino-router.sock.
If the socket is missing (dev PC / Windows), methods become no-ops.
"""

from __future__ import annotations

import logging
import socket
from typing import Any, Optional

log = logging.getLogger("bridge")

try:
    import msgpack
except ImportError:  # pragma: no cover
    msgpack = None  # type: ignore


class BridgeClient:
    def __init__(self, sock_path: str = "/var/run/arduino-router.sock", enabled: bool = True) -> None:
        self.sock_path = sock_path
        self.enabled = enabled
        self._msgid = 0
        # None = unknown, True = ok, False = unavailable (warn once)
        self._available: Optional[bool] = None
        if not enabled:
            self._available = False

    def _next_id(self) -> int:
        self._msgid = (self._msgid + 1) & 0x7FFFFFFF
        return self._msgid

    def _mark_unavailable(self, reason: str) -> None:
        if self._available is not False:
            log.warning("Bridge unavailable (%s): %s", self.sock_path, reason)
        self._available = False

    def _connect(self) -> Optional[socket.socket]:
        if not self.enabled:
            return None
        if msgpack is None:
            self._mark_unavailable("msgpack not installed")
            return None
        if self._available is False:
            return None

        af_unix = getattr(socket, "AF_UNIX", None)
        if af_unix is None:
            self._mark_unavailable("socket.AF_UNIX not supported on this platform")
            return None

        try:
            s = socket.socket(af_unix, socket.SOCK_STREAM)
            s.settimeout(0.5)
            s.connect(self.sock_path)
            self._available = True
            return s
        except (OSError, AttributeError) as e:
            self._mark_unavailable(str(e))
            return None

    def call(self, method: str, params: list[Any] | None = None) -> Any:
        """MessagePack-RPC request: [0, msgid, method, params]."""
        params = params or []
        sock = self._connect()
        if sock is None:
            return None
        msgid = self._next_id()
        try:
            payload = msgpack.packb([0, msgid, method, params], use_bin_type=True)
            sock.sendall(payload)
            data = sock.recv(4096)
            if not data:
                return None
            msg = msgpack.unpackb(data, raw=False)
            if isinstance(msg, list) and len(msg) >= 4 and msg[0] == 1:
                err, result = msg[2], msg[3]
                if err:
                    log.warning("RPC %s error: %s", method, err)
                    return None
                return result
            return msg
        except OSError as e:
            log.warning("RPC %s failed: %s", method, e)
            return None
        finally:
            sock.close()

    def notify(self, method: str, params: list[Any] | None = None) -> None:
        """Fire-and-forget: [2, method, params]."""
        params = params or []
        sock = self._connect()
        if sock is None:
            return
        try:
            payload = msgpack.packb([2, method, params], use_bin_type=True)
            sock.sendall(payload)
        except OSError as e:
            log.warning("notify %s failed: %s", method, e)
        finally:
            sock.close()

    def set_warn_level(self, level: str) -> None:
        self.call("set_warn_level", [level.upper()])

    def set_link_lost(self, lost: bool) -> None:
        self.call("set_link_lost", [bool(lost)])

    def get_state(self) -> Optional[str]:
        return self.call("get_state", [])

    def get_stop_zone(self) -> int:
        r = self.call("get_stop_zone", [])
        try:
            return int(r) if r is not None else 0
        except (TypeError, ValueError):
            return 0
