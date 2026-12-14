"""OpenCV DNN MobileNet-SSD — COCO/VOC person class.

Download prototxt + caffemodel into linux/models/ (gitignored weights).
If files are missing, detect() returns [] and logs once.
"""

from __future__ import annotations

import logging
from pathlib import Path
from typing import List, Optional

import numpy as np

from zones import Box

log = logging.getLogger("detector.mobilenet")

# VOC MobileNet-SSD class 15 = person (common OpenCV sample)
PERSON_CLASS_ID = 15


class MobileNetSsdDetector:
    def __init__(
        self,
        prototxt: str | Path = "models/MobileNetSSD_deploy.prototxt",
        caffemodel: str | Path = "models/MobileNetSSD_deploy.caffemodel",
        conf_thresh: float = 0.45,
        nms_thresh: float = 0.4,
        min_box_h_frac: float = 0.08,
    ) -> None:
        self.prototxt = Path(prototxt)
        self.caffemodel = Path(caffemodel)
        self.conf_thresh = conf_thresh
        self.nms_thresh = nms_thresh
        self.min_box_h_frac = min_box_h_frac
        self._net: Optional[object] = None
        self._warned = False
        self._load()

    def _load(self) -> None:
        try:
            import cv2
        except ImportError:
            log.error("opencv not installed")
            return
        if not self.prototxt.is_file() or not self.caffemodel.is_file():
            log.warning(
                "MobileNet-SSD weights missing (%s, %s) — using empty detections",
                self.prototxt,
                self.caffemodel,
            )
            return
        # OpenCV 4.x: readNetFromCaffe. OpenCV 5+ dropped Caffe — pin opencv<5.
        if hasattr(cv2.dnn, "readNetFromCaffe"):
            self._net = cv2.dnn.readNetFromCaffe(str(self.prototxt), str(self.caffemodel))
        else:
            self._net = cv2.dnn.readNet(str(self.caffemodel), str(self.prototxt))

    def detect(self, frame_bgr: np.ndarray) -> List[Box]:
        if self._net is None:
            if not self._warned:
                log.warning("MobileNet-SSD net not loaded")
                self._warned = True
            return []
        import cv2

        h, w = frame_bgr.shape[:2]
        blob = cv2.dnn.blobFromImage(
            cv2.resize(frame_bgr, (300, 300)),
            0.007843,
            (300, 300),
            127.5,
        )
        self._net.setInput(blob)
        detections = self._net.forward()

        min_h = self.min_box_h_frac * h
        rects: List[List[int]] = []
        scores: List[float] = []
        for i in range(detections.shape[2]):
            conf = float(detections[0, 0, i, 2])
            if conf < self.conf_thresh:
                continue
            class_id = int(detections[0, 0, i, 1])
            if class_id != PERSON_CLASS_ID:
                continue
            box = detections[0, 0, i, 3:7] * np.array([w, h, w, h])
            x1, y1, x2, y2 = (float(v) for v in box)
            x1, x2 = max(0.0, x1), min(float(w - 1), x2)
            y1, y2 = max(0.0, y1), min(float(h - 1), y2)
            if x2 <= x1 or (y2 - y1) < min_h:
                continue
            rects.append([int(x1), int(y1), int(x2 - x1), int(y2 - y1)])
            scores.append(conf)

        if not rects:
            return []
        keep = cv2.dnn.NMSBoxes(rects, scores, self.conf_thresh, self.nms_thresh)
        boxes: List[Box] = []
        for idx in np.array(keep).flatten():
            x, y, bw, bh = rects[int(idx)]
            boxes.append(Box(float(x), float(y), float(x + bw), float(y + bh)))
        return boxes
