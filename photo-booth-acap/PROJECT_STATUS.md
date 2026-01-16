# Photo Booth ACAP - Project Status & Handoff Document

**Last Updated:** 2026-01-16
**Target Camera:** Axis Q1728-LE (ARTPEC-9 / aarch64)
**Current Version:** v1.1.0 (Photo Booth) + DetectX with YOLOv5 support

---

## Current State Summary

### What's Working
- **Photo Booth ACAP v1.1.0** - Fully functional
  - Manual photo capture via web button
  - Photo gallery with thumbnail grid
  - MQTT subscription for gesture detection
  - Gesture callback triggers photo capture
  - Tested with manual `mosquitto_pub` commands

### What's Ready: Gesture Detection Model
- **Model trained successfully** via Google Colab (2026-01-16)
- **Model verified** - TFLite INT8 quantized, compatible with ARTPEC-9
- **Next step:** Copy model to DetectX, build, and deploy

---

## NEXT SESSION: Deploy Model to Camera

### Trained Model Location
```
/home/peremil/Documents/repos/axis/gesture-model/models/gesture_model_artpec9/
├── model.tflite    (1.79 MB) - INT8 quantized for ARTPEC-9
├── labels.txt      (30 bytes) - 5 class names
└── gesture.pt      (3.8 MB)  - PyTorch weights (backup)
```

### Verified Model Specifications
| Property | Value |
|----------|-------|
| Input shape | 640x640x3 UINT8 |
| Output shape | 25200 boxes x 10 values |
| Quantization scale | 0.00392157 (1/255) |
| Zero point | 0 |
| File size | 1.79 MB |

### Classes (5 total)
```
0: like        <-- triggers photo (thumbs up)
1: ok
2: peace       <-- triggers photo
3: stop        <-- triggers photo (palm)
4: no_gesture
```

---

## Step-by-Step Deployment

### Step 1: Copy Model to DetectX
```bash
cp /home/peremil/Documents/repos/axis/gesture-model/models/gesture_model_artpec9/model.tflite \
   /home/peremil/Documents/repos/axis/DetectX/app/model/

cp /home/peremil/Documents/repos/axis/gesture-model/models/gesture_model_artpec9/labels.txt \
   /home/peremil/Documents/repos/axis/DetectX/app/model/
```

### Step 2: Update model.json
Create/update `/home/peremil/Documents/repos/axis/DetectX/app/model/model.json`:
```json
{
  "modelWidth": 640,
  "modelHeight": 640,
  "quant": 0.00392157,
  "zeroPoint": 0,
  "boxes": 25200,
  "classes": 5,
  "objectness": 0.25,
  "nms": 0.45,
  "path": "model/model.tflite",
  "videoWidth": 800,
  "videoHeight": 600,
  "videoAspect": "4:3",
  "chip": "a9-dlpu-tflite"
}
```

### Step 3: Build DetectX
```bash
cd /home/peremil/Documents/repos/axis/DetectX
sudo docker build --progress=plain --no-cache --build-arg CHIP=aarch64 . -t detectx-gesture

# Extract .eap
CONTAINER_ID=$(sudo docker create detectx-gesture)
sudo docker cp $CONTAINER_ID:/opt/app/DetectX_*.eap ./DetectX_Gesture_aarch64.eap
sudo docker rm $CONTAINER_ID
sudo chown $USER:$USER DetectX_Gesture_aarch64.eap
```

### Step 4: Deploy to Camera
```bash
# Upload DetectX (replace PASSWORD and CAMERA_IP)
curl -u root:PASSWORD -F "file=@DetectX_Gesture_aarch64.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi

# Start DetectX
curl -u root:PASSWORD \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=detectx"
```

### Step 5: Test
```bash
# Monitor MQTT
mosquitto_sub -h CAMERA_IP -t "detectx/detection/#" -v

# Show thumbs up to camera
# Expected: {"detections":[{"label":"like","c":0.85,...}]}
```

---

## File Locations Summary

| Component | Location |
|-----------|----------|
| **Trained Model** | `/home/peremil/Documents/repos/axis/gesture-model/models/gesture_model_artpec9/` |
| **DetectX Source** | `/home/peremil/Documents/repos/axis/DetectX/` |
| **Photo Booth Source** | `/home/peremil/Documents/repos/axis/photobooth/photo-booth-acap/` |
| **Built Photo Booth EAP** | `Photo_Booth_1_1_0_aarch64.eap` |
| **Colab Notebook** | `/home/peremil/Documents/repos/axis/gesture-model/gesture_training_colab.ipynb` |
| **Kaggle Notebook** | `/home/peremil/Documents/repos/axis/gesture-model/gesture_training_kaggle.ipynb` |

---

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────┐
│  Photo Booth ACAP (v1.1.0)                                  │
│  - FastCGI web interface                                    │
│  - MQTT subscriber (detectx/detection/#)                    │
│  - Triggers photo on "like", "stop", "peace"                │
└─────────────────────────────────────────────────────────────┘
                            ▲
                            │ MQTT messages
                            │
┌─────────────────────────────────────────────────────────────┐
│  DetectX ACAP                                               │
│  - Loads YOLOv5 gesture model via LAROD                     │
│  - Runs inference on video frames                           │
│  - Publishes detections to MQTT                             │
└─────────────────────────────────────────────────────────────┘
                            ▲
                            │ TFLite INT8 model
                            │
┌─────────────────────────────────────────────────────────────┐
│  YOLOv5n Gesture Model (TRAINED - READY)                    │
│  - 5 classes: like, ok, peace, stop, no_gesture             │
│  - Trained on HaGRID-YOLO dataset (~7600 images)            │
│  - Exported as TFLite INT8 with per-tensor quantization     │
└─────────────────────────────────────────────────────────────┘
```

---

## Training Session Log (2026-01-16)

### What Was Done
1. Created Google Colab notebook for training
2. Downloaded HaGRID-YOLO dataset from Roboflow (direct URL, no API key)
3. Trained YOLOv5n for 50 epochs (~1.2 hours on T4 GPU)
4. Exported to TFLite INT8 with per-tensor quantization
5. Verified model locally with TensorFlow Lite

### Issues Encountered & Solutions
| Issue | Solution |
|-------|----------|
| PyTorch 2.6+ changed `torch.load()` default | Patched all files to add `weights_only=False` |
| Regex patch placed arg in wrong location | Created balanced parenthesis matching function |
| Colab free GPU quota exhausted | Created Kaggle notebook as backup |
| strip_optimizer error after training | Model was still saved - error was during cleanup |

### Training Notebooks (for future retraining)
- **Colab:** `gesture_training_colab.ipynb` - Fixed PyTorch 2.6+ compatibility
- **Kaggle:** `gesture_training_kaggle.ipynb` - Alternative with 30hrs/week GPU

---

## Key Learnings

1. **YOLOv10 not compatible with ARTPEC-9** - Uses INT64 operations unsupported by ArmNN
2. **YOLOv5 is proven** - DetectX was designed for YOLOv5
3. **Axis patch required** - Must use specific YOLOv5 commit (95ebf68f) with ARTPEC-9 patch
4. **PyTorch 2.6+ breaking change** - `torch.load()` now requires `weights_only=False` for model loading
5. **HaGRID-YOLO from Roboflow** - Direct download URL, no API key needed

---

## Notes

- **MQTT Broker:** Running on 192.168.50.141:1883 (dev machine)
- **Camera IP:** axis-b8a44ff11198 (check current)
- **Virtual env:** `source env/bin/activate` (in gesture-model folder)

---

**End of Handoff Document**
*Next action: Deploy trained model to DetectX and camera.*
