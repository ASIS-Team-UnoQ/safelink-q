"""SafeLink Q Linux terminal configuration (Role B)."""

from __future__ import annotations

import os
from dataclasses import dataclass, field

from dotenv import load_dotenv

load_dotenv()


def _env_float(name: str, default: float) -> float:
    return float(os.getenv(name, str(default)))


def _env_int(name: str, default: int) -> int:
    return int(os.getenv(name, str(default)))


@dataclass(frozen=True)
class LaneBands:
    """Fractions of frame height measured from the bottom (0 = bottom edge)."""

    red_max: float = 0.25
    orange_max: float = 0.45
    yellow_max: float = 0.70


def lanes_from_env() -> LaneBands:
    """Lane fractions from LANE_*_MAX; must stay ordered red < orange < yellow."""
    bands = LaneBands(
        red_max=_env_float("LANE_RED_MAX", LaneBands.red_max),
        orange_max=_env_float("LANE_ORANGE_MAX", LaneBands.orange_max),
        yellow_max=_env_float("LANE_YELLOW_MAX", LaneBands.yellow_max),
    )
    if not (0.0 < bands.red_max < bands.orange_max < bands.yellow_max <= 1.0):
        raise ValueError(f"LANE_*_MAX must satisfy 0 < red < orange < yellow <= 1, got {bands}")
    return bands


@dataclass(frozen=True)
class Config:
    esp_ip: str = os.getenv("ESP_IP", "192.168.4.1")
    udp_rx_port: int = _env_int("UDP_RX_PORT", 5005)
    udp_tx_port: int = _env_int("UDP_TX_PORT", 5006)
    link_lost_ms: int = _env_int("LINK_LOST_MS", 500)
    warn_keepalive_ms: int = _env_int("WARN_KEEPALIVE_MS", 300)
    bridge_sync_ms: int = _env_int("BRIDGE_SYNC_MS", 1000)
    detector: str = os.getenv("DETECTOR", "stub")
    detect_conf: float = _env_float("DETECT_CONF", 0.45)
    detect_nms: float = _env_float("DETECT_NMS", 0.4)
    detect_min_box_h_frac: float = _env_float("DETECT_MIN_BOX_H_FRAC", 0.08)
    level_raise_frames: int = _env_int("LEVEL_RAISE_FRAMES", 2)
    level_clear_frames: int = _env_int("LEVEL_CLEAR_FRAMES", 6)
    web_host: str = os.getenv("WEB_HOST", "0.0.0.0")
    web_port: int = _env_int("WEB_PORT", 8080)
    bridge_enabled: bool = os.getenv("BRIDGE_ENABLED", "1") not in ("0", "false", "False")
    router_sock: str = os.getenv("ROUTER_SOCK", "/var/run/arduino-router.sock")
    log_path: str = os.getenv("LOG_PATH", "logs/events.jsonl")
    lanes: LaneBands = field(default_factory=lanes_from_env)


def get_config() -> Config:
    return Config()
