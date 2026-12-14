"""Minimal Flask UI: recent events + latest JPEG."""

from __future__ import annotations

import sys
from pathlib import Path

from flask import Flask, Response, jsonify, render_template

# linux/ on path when run as `python web/app.py`
ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from config import get_config  # noqa: E402
from logger import EventLogger  # noqa: E402
from shared_state import SHARED  # noqa: E402

app = Flask(__name__)


@app.get("/")
def index():
    return render_template("index.html")


@app.get("/api/events")
def api_events():
    logger = SHARED.get("logger") or EventLogger()
    return jsonify(logger.recent(50))


@app.get("/api/status")
def api_status():
    return jsonify(
        {
            "level": SHARED.get("level", "CLEAR"),
            "raw_level": SHARED.get("raw_level", "CLEAR"),
            "link_lost": bool(SHARED.get("link_lost", True)),
            "has_frame": SHARED.get("jpeg") is not None,
            "boxes": SHARED.get("boxes", []),
            "frame_size": SHARED.get("frame_size", [320, 240]),
            "lanes": SHARED.get("lanes", {}),
        }
    )


@app.get("/api/frame.jpg")
def api_frame():
    jpeg = SHARED.get("jpeg")
    if not jpeg:
        return Response(status=404)
    return Response(jpeg, mimetype="image/jpeg")


def main() -> None:
    cfg = get_config()
    app.run(host=cfg.web_host, port=cfg.web_port, debug=False, threaded=True)


if __name__ == "__main__":
    main()
