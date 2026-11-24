#!/usr/bin/env python3
"""Send a fake WARN_* to the ESP node (integration without AI).

Usage (from linux/):
  python -m tools.send_fake_warn RED
  python -m tools.send_fake_warn CLEAR --ip 192.168.4.2
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# Allow `python tools/send_fake_warn.py` from linux/
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from config import get_config
from warn_sender import WarnSender


def main() -> int:
    p = argparse.ArgumentParser(description="Send WARN_* UDP to ESP node")
    p.add_argument(
        "level",
        choices=["CLEAR", "YELLOW", "ORANGE", "RED", "WARN_CLEAR", "WARN_YELLOW", "WARN_ORANGE", "WARN_RED"],
        help="Warn level or full WARN_* command",
    )
    p.add_argument("--ip", default=None, help="ESP IP (default from .env / config)")
    p.add_argument("--port", type=int, default=None)
    args = p.parse_args()

    cfg = get_config()
    ip = args.ip or cfg.esp_ip
    port = args.port or cfg.udp_tx_port
    sender = WarnSender(ip, port)

    level = args.level.upper()
    if level.startswith("WARN_"):
        sender.send_raw(level)
        print(f"sent {level} -> {ip}:{port}")
    else:
        sender.send_level(level, only_if_changed=False)
        print(f"sent WARN_{level} -> {ip}:{port}")
    sender.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
