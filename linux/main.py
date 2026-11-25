#!/usr/bin/env python3
"""SafeLink Q Linux terminal loop: UDP RX → detect → zones → WARN + Bridge."""

from __future__ import annotations

import logging
import signal
import sys
import threading
import time
from typing import Optional

import numpy as np

from bridge_client import BridgeClient
from config import get_config
from detector.mobilenet_ssd import MobileNetSsdDetector
from detector.stub import StubDetector
from logger import EventLogger
from shared_state import SHARED
from udp_receiver import UdpReceiver
from warn_sender import WarnSender
from zones import boxes_to_level

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s %(levelname)s %(name)s: %(message)s",
)
log = logging.getLogger("main")


def decode_jpeg(data: bytes) -> Optional[np.ndarray]:
    try:
        import cv2
    except ImportError:
        return None
    arr = np.frombuffer(data, dtype=np.uint8)
    frame = cv2.imdecode(arr, cv2.IMREAD_COLOR)
    return frame


def build_detector(name: str):
    if name == "mobilenet_ssd":
        return MobileNetSsdDetector()
    return StubDetector(band="RED")


def _start_web(cfg) -> None:
    from web.app import app

    def _run():
        app.run(host=cfg.web_host, port=cfg.web_port, debug=False, threaded=True, use_reloader=False)

    t = threading.Thread(target=_run, name="web", daemon=True)
    t.start()
    log.info("web UI http://%s:%s", cfg.web_host, cfg.web_port)


def main() -> int:
    cfg = get_config()
    events = EventLogger(cfg.log_path)
    SHARED["logger"] = events

    rx = UdpReceiver(cfg.udp_rx_port)
    warn = WarnSender(cfg.esp_ip, cfg.udp_tx_port)
    bridge = BridgeClient(cfg.router_sock, enabled=cfg.bridge_enabled)
    detector = build_detector(cfg.detector)

    rx.start()
    log.info(
        "listening UDP %s; WARN → %s:%s; detector=%s",
        cfg.udp_rx_port,
        cfg.esp_ip,
        cfg.udp_tx_port,
        cfg.detector,
    )
    events.log("system", "CLEAR", detail="terminal_start")

    if getattr(cfg, "web_enabled", True):
        # WEB_ENABLED defaults on; set WEB_ENABLED=0 to disable
        import os

        if os.getenv("WEB_ENABLED", "1") not in ("0", "false", "False"):
            _start_web(cfg)

    stop = threading.Event()

    def _sig(*_args):
        stop.set()

    signal.signal(signal.SIGINT, _sig)
    signal.signal(signal.SIGTERM, _sig)

    last_level = "CLEAR"
    last_link_lost: Optional[bool] = None

    while not stop.is_set():
        link_lost = rx.is_link_lost(cfg.link_lost_ms)
        SHARED["link_lost"] = link_lost
        if link_lost != last_link_lost:
            bridge.set_link_lost(link_lost)
            tag = "LINK_LOST" if link_lost else "LINK_OK"
            events.log("link", tag, detail="link_change")
            log.info("link → %s", tag)
            last_link_lost = link_lost

        jpeg = rx.get_latest_jpeg()
        if jpeg:
            SHARED["jpeg"] = jpeg

        level = "CLEAR"
        if jpeg and not link_lost:
            frame = decode_jpeg(jpeg)
            if frame is not None:
                boxes = detector.detect(frame)
                level = boxes_to_level(boxes, frame.shape[0], cfg.lanes)

        SHARED["level"] = level

        if level != last_level:
            warn.send_level(level, only_if_changed=False)
            bridge.set_warn_level(level)
            events.log("ai", level, detail="warn_change")
            log.info("warn → %s", level)
            last_level = level

        time.sleep(0.05)

    rx.stop()
    warn.close()
    events.log("system", "CLEAR", detail="terminal_stop")
    return 0


if __name__ == "__main__":
    sys.exit(main())
