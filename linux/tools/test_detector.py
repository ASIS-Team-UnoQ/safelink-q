#!/usr/bin/env python3
"""Verify MobileNet-SSD detects a person on models/sample_person.jpg.

Usage (from linux/):
  python -m tools.download_models
  python -m tools.test_detector
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import cv2

from config import get_config
from detector.mobilenet_ssd import MobileNetSsdDetector
from zones import boxes_to_level


ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "models"
SAMPLE = MODELS / "sample_person.jpg"
PROTOTXT = MODELS / "MobileNetSSD_deploy.prototxt"
CAFFEMODEL = MODELS / "MobileNetSSD_deploy.caffemodel"


def main() -> int:
    if not PROTOTXT.is_file() or not CAFFEMODEL.is_file():
        print("Weights missing. Run: python -m tools.download_models", file=sys.stderr)
        return 2
    if not SAMPLE.is_file():
        print("sample_person.jpg missing. Run: python -m tools.download_models", file=sys.stderr)
        return 2

    frame = cv2.imread(str(SAMPLE))
    if frame is None:
        print(f"Failed to read {SAMPLE}", file=sys.stderr)
        return 1

    cfg = get_config()
    print(
        f"params: DETECT_CONF={cfg.detect_conf} DETECT_NMS={cfg.detect_nms} "
        f"DETECT_MIN_BOX_H_FRAC={cfg.detect_min_box_h_frac} lanes={cfg.lanes}"
    )
    det = MobileNetSsdDetector(
        prototxt=PROTOTXT,
        caffemodel=CAFFEMODEL,
        conf_thresh=cfg.detect_conf,
        nms_thresh=cfg.detect_nms,
        min_box_h_frac=cfg.detect_min_box_h_frac,
    )
    boxes = det.detect(frame)
    if not boxes:
        print("FAIL: no person boxes on sample_person.jpg", file=sys.stderr)
        return 1

    level = boxes_to_level(boxes, frame.shape[0], cfg.lanes)
    print(f"OK: {len(boxes)} person box(es); lane_level={level} (lane depends on feet Y)")
    for i, b in enumerate(boxes):
        print(f"  [{i}] ({b.x1:.0f},{b.y1:.0f})-({b.x2:.0f},{b.y2:.0f})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
