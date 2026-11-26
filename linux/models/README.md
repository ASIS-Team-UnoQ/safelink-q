# Model weights (local, gitignored)

## Files (after download)

| File | Role |
|------|------|
| `MobileNetSSD_deploy.prototxt` | Network config |
| `MobileNetSSD_deploy.caffemodel` | VOC weights (~22 MB) |
| `sample_person.jpg` | Dry-run image (OpenCV `messi5.jpg`) |

Do **not** commit `.caffemodel` / `.jpg` (see repo `.gitignore`).

## Download + test (from `linux/`)

```powershell
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt   # pins opencv-python-headless<5 (Caffe DNN)
python -m tools.download_models
python -m tools.test_detector     # expect ≥1 person box
```

Attribution: `sample_person.jpg` from OpenCV samples (`messi5.jpg`, OpenCV license).

## Blank sim vs sample

- Default `sim_node` synthetic gray/red frame → MobileNet usually finds **nobody** → `WARN_CLEAR` (expected).
- For real detection over UDP:  
  `python -m tools.sim_node --jpeg-file models\sample_person.jpg`  
  with `.env` `DETECTOR=mobilenet_ssd`.

## OpenCV note

OpenCV **5.x** removed Caffe loaders. This project requires **`opencv-python-headless>=4.8,<5`**.
