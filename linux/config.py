"""SafeLink Q Linux terminal configuration (Role B)."""

from __future__ import annotations

import os
from dataclasses import dataclass

from dotenv import load_dotenv

load_dotenv()


@dataclass(frozen=True)
class LaneBands:
    """Fractions of frame height measured from the bottom (0 = bottom edge)."""

    red_max: float = 0.25
    orange_max: float = 0.45
    yellow_max: float = 0.70


@dataclass(frozen=True)
class Config:
    esp_ip: str = os.getenv("ESP_IP", "192.168.4.2")
    udp_rx_port: int = int(os.getenv("UDP_RX_PORT", "5005"))
    udp_tx_port: int = int(os.getenv("UDP_TX_PORT", "5006"))
    link_lost_ms: int = int(os.getenv("LINK_LOST_MS", "500"))
    detector: str = os.getenv("DETECTOR", "stub")
    web_host: str = os.getenv("WEB_HOST", "0.0.0.0")
    web_port: int = int(os.getenv("WEB_PORT", "8080"))
    bridge_enabled: bool = os.getenv("BRIDGE_ENABLED", "1") not in ("0", "false", "False")
    router_sock: str = os.getenv("ROUTER_SOCK", "/var/run/arduino-router.sock")
    log_path: str = os.getenv("LOG_PATH", "logs/events.jsonl")
    lanes: LaneBands = LaneBands()


def get_config() -> Config:
    return Config()
