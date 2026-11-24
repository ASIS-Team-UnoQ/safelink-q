"""UDP 5005 receiver: JPEG (last frame only) + JSON heartbeat."""

from __future__ import annotations

import json
import socket
import threading
import time
from dataclasses import dataclass, field
from typing import Optional


@dataclass
class ReceiverState:
    last_jpeg: Optional[bytes] = None
    last_jpeg_mono: float = 0.0
    last_hb_mono: float = 0.0
    last_hb: dict = field(default_factory=dict)
    frames: int = 0
    heartbeats: int = 0
    lock: threading.Lock = field(default_factory=threading.Lock)

    def touch_traffic(self) -> None:
        # Any valid datagram counts as link activity
        pass

    def last_rx_mono(self) -> float:
        return max(self.last_jpeg_mono, self.last_hb_mono)


class UdpReceiver:
    def __init__(self, port: int = 5005, bind_ip: str = "0.0.0.0") -> None:
        self.port = port
        self.bind_ip = bind_ip
        self.state = ReceiverState()
        self._stop = threading.Event()
        self._thread: Optional[threading.Thread] = None
        self._sock: Optional[socket.socket] = None

    def start(self) -> None:
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._sock.bind((self.bind_ip, self.port))
        self._sock.settimeout(0.2)
        self._thread = threading.Thread(target=self._loop, name="udp-rx", daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop.set()
        if self._thread:
            self._thread.join(timeout=1.0)
        if self._sock:
            self._sock.close()
            self._sock = None

    def get_latest_jpeg(self) -> Optional[bytes]:
        with self.state.lock:
            return self.state.last_jpeg

    def is_link_lost(self, threshold_ms: int) -> bool:
        with self.state.lock:
            last = self.state.last_rx_mono()
        if last <= 0:
            return True
        return (time.monotonic() - last) * 1000.0 >= threshold_ms

    def _loop(self) -> None:
        assert self._sock is not None
        while not self._stop.is_set():
            try:
                data, _addr = self._sock.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                break
            if not data:
                continue
            now = time.monotonic()
            if len(data) >= 2 and data[0] == 0xFF and data[1] == 0xD8:
                with self.state.lock:
                    self.state.last_jpeg = data
                    self.state.last_jpeg_mono = now
                    self.state.frames += 1
                continue
            try:
                obj = json.loads(data.decode("utf-8"))
            except (UnicodeDecodeError, json.JSONDecodeError):
                continue
            if isinstance(obj, dict) and obj.get("type") == "hb":
                with self.state.lock:
                    self.state.last_hb = obj
                    self.state.last_hb_mono = now
                    self.state.heartbeats += 1
