#!/usr/bin/env python3
"""Download MobileNet-SSD weights + sample person JPEG into linux/models/.

Usage (from linux/):
  python -m tools.download_models
  python -m tools.download_models --force
"""

from __future__ import annotations

import argparse
import hashlib
import sys
import urllib.error
import urllib.request
from pathlib import Path

MODELS_DIR = Path(__file__).resolve().parents[1] / "models"

# chuanqi305 MobileNet-SSD @ commit used by opencv_extra testdata
PROTOTXT_URL = (
    "https://raw.githubusercontent.com/chuanqi305/MobileNet-SSD/"
    "97406996b1eee2d40eb0a00ae567cf41e23369f9/deploy.prototxt"
)
CAFFEMODEL_URL = (
    "https://raw.githubusercontent.com/chuanqi305/MobileNet-SSD/"
    "97406996b1eee2d40eb0a00ae567cf41e23369f9/mobilenet_iter_73000.caffemodel"
)
CAFFEMODEL_SHA1 = "19e3ec38842f3e68b02c07a1c24424a1e9db57e9"

# OpenCV samples (BSD) — contains a clear person for VOC class 15 dry-run
SAMPLE_JPG_URL = (
    "https://raw.githubusercontent.com/opencv/opencv/"
    "4.10.0/samples/data/messi5.jpg"
)
SAMPLE_ATTR = (
    "sample_person.jpg from OpenCV samples/data/messi5.jpg (OpenCV license); "
    "see models/README.md"
)

FILES = [
    {
        "name": "MobileNetSSD_deploy.prototxt",
        "url": PROTOTXT_URL,
        "min_bytes": 1024,
        "sha1": None,
    },
    {
        "name": "MobileNetSSD_deploy.caffemodel",
        "url": CAFFEMODEL_URL,
        "min_bytes": 10 * 1024 * 1024,
        "sha1": CAFFEMODEL_SHA1,
    },
    {
        "name": "sample_person.jpg",
        "url": SAMPLE_JPG_URL,
        "min_bytes": 5 * 1024,
        "sha1": None,
    },
]


def _sha1_file(path: Path) -> str:
    h = hashlib.sha1()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def _ok(path: Path, min_bytes: int, sha1: str | None) -> bool:
    if not path.is_file() or path.stat().st_size < min_bytes:
        return False
    if sha1 and _sha1_file(path).lower() != sha1.lower():
        return False
    return True


def _download(url: str, dest: Path) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    tmp = dest.with_suffix(dest.suffix + ".part")
    print(f"Downloading {dest.name} …", flush=True)
    req = urllib.request.Request(url, headers={"User-Agent": "SafeLink-Q-download_models/1.0"})
    with urllib.request.urlopen(req, timeout=120) as resp, tmp.open("wb") as out:
        while True:
            chunk = resp.read(1024 * 1024)
            if not chunk:
                break
            out.write(chunk)
    tmp.replace(dest)


def main() -> int:
    p = argparse.ArgumentParser(description="Download MobileNet-SSD models + sample JPEG")
    p.add_argument("--force", action="store_true", help="Re-download even if files look valid")
    args = p.parse_args()

    MODELS_DIR.mkdir(parents=True, exist_ok=True)
    print(SAMPLE_ATTR, flush=True)

    for item in FILES:
        dest = MODELS_DIR / item["name"]
        if not args.force and _ok(dest, item["min_bytes"], item["sha1"]):
            print(f"OK (cached): {dest.name} ({dest.stat().st_size} bytes)", flush=True)
            continue
        try:
            _download(item["url"], dest)
        except (urllib.error.URLError, OSError, TimeoutError) as e:
            print(f"ERROR downloading {item['name']}: {e}", file=sys.stderr)
            print("Check network/firewall and retry.", file=sys.stderr)
            return 1
        if not _ok(dest, item["min_bytes"], item["sha1"]):
            print(
                f"ERROR: {dest.name} failed size/SHA1 check "
                f"(size={dest.stat().st_size if dest.is_file() else 0})",
                file=sys.stderr,
            )
            return 1
        print(f"OK: {dest.name} ({dest.stat().st_size} bytes)", flush=True)

    print("All models ready under linux/models/", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
