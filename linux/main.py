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
from level_filter import LevelFilter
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


def build_detector(cfg):
    if cfg.detector == "mobilenet_ssd":
        return MobileNetSsdDetector(
            conf_thresh=cfg.detect_conf,
            nms_thresh=cfg.detect_nms,
            min_box_h_frac=cfg.detect_min_box_h_frac,
        )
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
    detector = build_detector(cfg)
    level_filter = LevelFilter(cfg.level_raise_frames, cfg.level_clear_frames)
    SHARED["lanes"] = {
        "red_max": cfg.lanes.red_max,
        "orange_max": cfg.lanes.orange_max,
        "yellow_max": cfg.lanes.yellow_max,
    }

    rx.start()
    log.info(
        "listening UDP %s; WARN → %s:%s every %sms; detector=%s",
        cfg.udp_rx_port,
        cfg.esp_ip,
        cfg.udp_tx_port,
        cfg.warn_keepalive_ms,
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
    last_jpeg: Optional[bytes] = None
    next_warn_at = 0.0
    next_bridge_at = 0.0

    while not stop.is_set():
        now = time.monotonic()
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

        if link_lost:
            level_filter.reset("CLEAR")
            SHARED["boxes"] = []
        elif jpeg is not None and jpeg is not last_jpeg:
            # Count each camera frame once so hysteresis is in frames, not loop ticks.
            last_jpeg = jpeg
            frame = decode_jpeg(jpeg)
            if frame is not None:
                boxes = detector.detect(frame)
                raw = boxes_to_level(boxes, frame.shape[0], cfg.lanes)
                level_filter.update(raw)
                SHARED["boxes"] = [[b.x1, b.y1, b.x2, b.y2] for b in boxes]
                SHARED["frame_size"] = [frame.shape[1], frame.shape[0]]
                SHARED["raw_level"] = raw

        level = level_filter.level
        SHARED["level"] = level

        if level != last_level:
            warn.send_level(level, only_if_changed=False)
            bridge.set_warn_level(level)
            events.log("ai", level, detail="warn_change")
            log.info("warn → %s", level)
            last_level = level
            next_warn_at = now + cfg.warn_keepalive_ms / 1000.0
            next_bridge_at = now + cfg.bridge_sync_ms / 1000.0

        # Keepalive: the ESP treats WARN silence as LINK LOST, and a dropped
        # WARN_CLEAR must not leave its alarm stuck.
        if now >= next_warn_at:
            warn.send_level(level, only_if_changed=False)
            next_warn_at = now + cfg.warn_keepalive_ms / 1000.0

        # The MCU resets its warn level on KEY RESET; re-sync so UYARI comes back.
        if now >= next_bridge_at:
            bridge.set_warn_level(level)
            bridge.set_link_lost(link_lost)
            next_bridge_at = now + cfg.bridge_sync_ms / 1000.0

        time.sleep(0.02)

    rx.stop()
    warn.close()
    events.log("system", "CLEAR", detail="terminal_stop")
    return 0


if __name__ == "__main__":
    sys.exit(main())
