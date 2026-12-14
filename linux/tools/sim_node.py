#!/usr/bin/env python3
"""Fake ESP node for offline dry-run (PROTOCOL v1).

Sends heartbeat + JPEG to UDP 5005 and optionally listens for WARN_* on 5006.

Usage (from linux/):
  python -m tools.sim_node
  python -m tools.sim_node --stop-after 2
"""

from __future__ import annotations

import argparse
import json
import socket
import sys
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))


def make_jpeg(width: int = 320, height: int = 240) -> bytes:
    try:
        import cv2
        import numpy as np
    except ImportError as e:
        raise SystemExit(f"OpenCV required for sim JPEG: {e}") from e

    # Synthetic frame: gray + bottom red band (visual only; stub ignores pixels)
    frame = np.full((height, width, 3), 40, dtype=np.uint8)
    frame[int(height * 0.75) :, :, 2] = 200
    frame[int(height * 0.75) :, :, 1] = 40
    frame[int(height * 0.75) :, :, 0] = 40
    ok, buf = cv2.imencode(".jpg", frame, [int(cv2.IMWRITE_JPEG_QUALITY), 70])
    if not ok:
        raise SystemExit("cv2.imencode failed")
    data = buf.tobytes()
    if len(data) < 2 or data[0] != 0xFF or data[1] != 0xD8:
        raise SystemExit("encoded buffer is not JPEG")
    return data


MAX_UDP_JPEG = 60000


def fit_jpeg_for_udp(jpeg: bytes) -> bytes:
    """Re-encode as QVGA (like the ESP camera) when the file exceeds one datagram."""
    if len(jpeg) <= MAX_UDP_JPEG:
        return jpeg
    import cv2
    import numpy as np

    frame = cv2.imdecode(np.frombuffer(jpeg, dtype=np.uint8), cv2.IMREAD_COLOR)
    if frame is None:
        raise SystemExit("cv2.imdecode failed")
    frame = cv2.resize(frame, (320, 240), interpolation=cv2.INTER_AREA)
    ok, buf = cv2.imencode(".jpg", frame, [int(cv2.IMWRITE_JPEG_QUALITY), 70])
    if not ok:
        raise SystemExit("cv2.imencode failed")
    return buf.tobytes()


def warn_listener(bind: str, port: int, stop: threading.Event) -> None:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((bind, port))
    sock.settimeout(0.3)
    print(f"[sim] listening WARN on {bind}:{port}", flush=True)
    while not stop.is_set():
        try:
            data, addr = sock.recvfrom(2048)
        except socket.timeout:
            continue
        except OSError:
            break
        text = data.decode("ascii", errors="replace").strip()
        print(f"[sim] WARN from {addr[0]}:{addr[1]} → {text}", flush=True)
    sock.close()


def main() -> int:
    p = argparse.ArgumentParser(description="Simulate ESP node UDP traffic")
    p.add_argument("--target-host", default="127.0.0.1")
    p.add_argument("--target-port", type=int, default=5005)
    p.add_argument("--warn-bind", default="0.0.0.0")
    p.add_argument("--warn-port", type=int, default=5006)
    p.add_argument("--interval-hb", type=float, default=0.3, help="seconds between heartbeats")
    p.add_argument("--jpeg-every", type=float, default=0.5, help="seconds between JPEG frames")
    p.add_argument(
        "--stop-after",
        type=float,
        default=0.0,
        help="stop TX after N seconds (0=never); WARN listener keeps running",
    )
    p.add_argument("--no-listen-warn", action="store_true")
    p.add_argument(
        "--jpeg-file",
        default=None,
        help="Replay this JPEG file on UDP 5005 instead of synthetic frame "
        "(for MobileNet dry-run; blank synthetic frames usually detect nobody)",
    )
    args = p.parse_args()

    if args.jpeg_file:
        path = Path(args.jpeg_file)
        if not path.is_file():
            raise SystemExit(f"jpeg file not found: {path}")
        jpeg = path.read_bytes()
        if len(jpeg) < 2 or jpeg[0] != 0xFF or jpeg[1] != 0xD8:
            raise SystemExit(f"not a JPEG (missing FF D8): {path}")
        print(f"[sim] using file {path} ({len(jpeg)} bytes)", flush=True)
        jpeg = fit_jpeg_for_udp(jpeg)
    else:
        jpeg = make_jpeg()
    print(f"[sim] JPEG size={len(jpeg)} bytes → {args.target_host}:{args.target_port}", flush=True)

    stop = threading.Event()
    warn_thread = None
    if not args.no_listen_warn:
        warn_thread = threading.Thread(
            target=warn_listener,
            args=(args.warn_bind, args.warn_port, stop),
            name="warn-rx",
            daemon=True,
        )
        warn_thread.start()

    tx = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    dest = (args.target_host, args.target_port)
    seq = 0
    t0 = time.monotonic()
    next_hb = t0
    next_jpeg = t0
    transmitting = True

    try:
        while True:
            now = time.monotonic()
            if args.stop_after > 0 and transmitting and (now - t0) >= args.stop_after:
                transmitting = False
                print(
                    f"[sim] TX stopped after {args.stop_after}s (LINK LOST test); "
                    "WARN listener still up — Ctrl+C to exit",
                    flush=True,
                )

            if transmitting:
                if now >= next_hb:
                    seq += 1
                    hb = {
                        "type": "hb",
                        "node_id": "sim-1",
                        "seq": seq,
                        "ts_ms": int(now * 1000),
                    }
                    tx.sendto(json.dumps(hb, separators=(",", ":")).encode("utf-8"), dest)
                    next_hb = now + args.interval_hb
                if now >= next_jpeg:
                    tx.sendto(jpeg, dest)
                    next_jpeg = now + args.jpeg_every

            time.sleep(0.05)
    except KeyboardInterrupt:
        print("\n[sim] bye", flush=True)
    finally:
        stop.set()
        tx.close()
        if warn_thread:
            warn_thread.join(timeout=1.0)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
