# Hand Gesture Detection Integration Plan

## Current Status

**Photo Booth ACAP:** ✅ Fully functional
- MQTT subscription working
- Message parsing working
- Gesture detection callback working
- Photo capture triggered correctly
- Tested with manual mosquitto_pub commands

**DetectX ACAP:** ❌ Model loading error
```
Model_Setup: Unable to load model: TfLiteArmnnDelegate: Exception
(optimizationViews must have a valid subgraph.)
```

**Root cause:** TensorFlow Lite model format incompatibility with ARTPEC-9 runtime

---

## Three Paths Forward

### Path A: Fix DetectX Model Conversion (Recommended)
**Effort:** Medium (3-5 hours)
**Pros:** Keeps your MQTT architecture, separation of concerns, proven approach
**Cons:** Requires external MQTT broker, two ACAPs

### Path B: Implement Native LAROD
**Effort:** High (8-12 hours)
**Pros:** Single ACAP, no dependencies, better performance
**Cons:** More complex code, tighter coupling

### Path C: Continue Manual Testing
**Effort:** None (0 hours)
**Pros:** Works right now for demos
**Cons:** Not practical for production use

---

## Path A Details: Fix DetectX Model Conversion

### Problem Analysis
DetectX uses TensorFlow Lite models. The model you're using was either:
- Not converted with ARTPEC-9 compatibility flags
- Using per-channel quantization (ARTPEC-9 needs per-tensor)
- Missing Axis-specific patches

### Solution: Use Axis-Patched YOLOv5

Axis provides a patched version of YOLOv5 specifically for ARTPEC-9 that fixes TFLite compatibility.

### Implementation Steps

#### Step 1: Set Up YOLOv5 Export Environment
```bash
# Clone YOLOv5 at specific commit with ARTPEC-9 support
git clone https://github.com/ultralytics/yolov5
cd yolov5
git checkout 95ebf68f92196975e53ebc7e971d0130432ad107

# Apply Axis ARTPEC-9 patch
curl -L https://acap-ml-models.s3.amazonaws.com/yolov5/yolov5_artpec9.patch | git apply

# Install dependencies
pip install -r requirements.txt
```

#### Step 2: Train or Use Pre-trained Gesture Model
**Option A - Use existing gesture model:**
If you already have gesture.pt weights, use them

**Option B - Train new model:**
```bash
# Train on gesture dataset (thumbs_up, peace, palm)
python train.py --data gestures.yaml --weights yolov5s.pt --img 640 --epochs 50
```

#### Step 3: Export to ARTPEC-9 Compatible TFLite
```bash
# Export with ARTPEC-9 compatible flags
python export.py \
  --weights gesture.pt \
  --include tflite \
  --int8 \
  --per-tensor \
  --img-size 640 \
  --batch 1
```

**Critical flags:**
- `--int8`: INT8 quantization (required for ARTPEC-9)
- `--per-tensor`: Per-tensor quantization (NOT per-channel)
- `--img-size 640`: Standard input size
- Output: `gesture-int8.tflite`

#### Step 4: Test Model with DetectX
```bash
# Copy model to DetectX directory
cp gesture-int8.tflite /path/to/detectx/model.tflite
cp labels.txt /path/to/detectx/labels.txt

# labels.txt content:
# thumbs_up
# peace
# palm

# Rebuild DetectX ACAP
# Deploy to camera
# Check logs for successful model loading
```

#### Step 5: Verify End-to-End
```bash
# Monitor MQTT messages
mosquitto_sub -h 192.168.50.141 -t "detectx/detection/#" -v

# Check Photo Booth logs
journalctl -u photo_booth -f

# Perform gesture in front of camera
# Verify:
# 1. DetectX publishes MQTT message
# 2. Photo Booth receives message
# 3. Photo is captured
```

### Files Needed
- YOLOv5 training data (images + labels)
- gesture.pt weights (trained model)
- DetectX ACAP source or .eap file

### Expected Outcome
✓ DetectX loads model successfully
✓ Publishes MQTT messages on gesture detection
✓ Photo Booth captures photos automatically

---

## Path B Details: Native LAROD Integration

### Architecture Change
Instead of DetectX publishing MQTT → Photo Booth subscribing:
- Photo Booth loads TFLite model directly via LAROD
- Runs inference on VDO frames
- Triggers photo capture on detection

### Implementation Steps

#### Step 1: Add LAROD Components to Photo Booth

**Files to create:**
- `app/larod_model.c` / `app/larod_model.h` - LAROD wrapper
- `app/gesture_inference.c` / `app/gesture_inference.h` - Inference logic

**Based on:** `/home/peremil/Documents/repos/axis/acap-native-sdk-examples/object-detection-yolov5/`

#### Step 2: Integrate LAROD with VDO Stream

Your Photo Booth already has:
- VDO stream capture (`image_handler.c`)
- Frame processing capability

Add:
- LAROD model loading
- Frame preprocessing (resize, normalize)
- Inference invocation
- Output parsing

#### Step 3: Replace MQTT Subscription

**Remove:**
- MQTT client initialization
- MQTT subscription logic

**Keep:**
- Gesture callback mechanism
- Debounce logic
- Confidence thresholding

**Add:**
- LAROD inference thread
- Frame buffer management
- Detection result parsing

#### Step 4: Update Configuration

**config.json changes:**
```json
{
  "gesture_detection": {
    "enabled": true,
    "confidence_threshold": 0.75,
    "debounce_seconds": 5,
    "model_path": "/usr/local/packages/photo_booth/gesture.tflite",  // NEW
    "inference_fps": 10  // NEW - how often to run inference
    // REMOVE: mqtt_broker, mqtt_port
  }
}
```

#### Step 5: Update Makefile

**Add dependencies:**
```makefile
PKGS = gio-2.0 vdostream larod  # Add larod
LDLIBS += -llarod
```

**Add source files:**
```makefile
SRCS = main.c \
       webserver.c \
       image_handler.c \
       larod_model.c \        # NEW
       gesture_inference.c \  # NEW
       gesture_detector.c \   # MODIFIED - remove MQTT, add LAROD
       ...
```

### Code Changes Required

**Estimated lines of code:** ~500 lines

**Key functions needed:**
- `larod_model_init()` - Load TFLite model
- `larod_model_infer()` - Run inference on frame
- `preprocess_frame()` - Resize/normalize for model input
- `parse_detection_output()` - Extract bounding boxes and labels
- `inference_thread()` - Continuous inference loop

### Reference Implementation
Use as template:
```
/home/peremil/Documents/repos/axis/acap-native-sdk-examples/object-detection-yolov5/app/
├── model.c / model.h           # LAROD wrapper - adapt this
├── imgprovider.c / imgprovider.h  # VDO integration - you have similar
└── main.c                      # Initialization flow - adapt for Photo Booth
```

### Pros of Native LAROD
1. No external MQTT broker needed
2. Single ACAP deployment
3. Better performance (no IPC overhead)
4. Direct control over inference timing
5. Easier to debug

### Cons of Native LAROD
1. More complex codebase
2. Tighter coupling between detection and app
3. Harder to swap models (requires recompilation)
4. More code to maintain

---

## Path C Details: Manual Testing

### Current State
Your Photo Booth already works perfectly with manual MQTT publishing:

```bash
mosquitto_pub -h 192.168.50.141 -t "detectx/detection/test" \
  -m '{"detections":[{"label":"thumbs_up","c":85,"x":274,"y":224,"w":180,"h":104}]}'
```

### Use Cases
- Demos and presentations
- Development testing
- Proof of concept
- While fixing DetectX in background

### Limitations
- Not suitable for production
- Requires manual trigger
- Can't detect actual gestures

### Status
✓ Already working
✓ Zero additional effort needed

---

## Comparison Matrix

| Aspect | Path A: Fix DetectX | Path B: Native LAROD | Path C: Manual |
|--------|---------------------|---------------------|----------------|
| **Effort** | Medium (3-5 hrs) | High (8-12 hrs) | None |
| **Timeline** | 1-2 days | 1-2 weeks | Immediate |
| **Dependencies** | MQTT broker | None | mosquitto_pub |
| **Maintenance** | Low (separate ACAPs) | Medium (integrated code) | N/A |
| **Performance** | Good | Excellent | N/A |
| **Flexibility** | Easy model swap | Requires recompilation | N/A |
| **Production Ready** | Yes | Yes | No |
| **Code Changes** | None in Photo Booth | ~500 lines | None |
| **Risk** | Low (known solution) | Medium (new implementation) | None |

---

## Recommended Approach

**For Production:** Path A (Fix DetectX)
- Keeps your proven MQTT architecture
- Minimal changes to Photo Booth
- Axis-patched YOLOv5 export is well-documented
- DetectX is maintained by pandosme (Axis developer)

**For Learning/Control:** Path B (Native LAROD)
- More control over inference
- Better long-term architecture
- No external dependencies
- Axis provides complete examples

**For Demos Now:** Path C (Manual Testing)
- Already working
- Use while fixing DetectX

---

## My Recommendation

**Start with Path A**, with fallback to Path B if needed:

### Week 1: Try DetectX Fix
1. Export model with Axis-patched YOLOv5
2. Test with DetectX
3. If it works → Done! ✓
4. If it doesn't work → Investigate further or pivot

### Week 2 (if needed): Implement LAROD
1. Analyze YOLOv5 example code
2. Integrate LAROD into Photo Booth
3. Test end-to-end
4. Deploy

### Meanwhile: Use Manual Testing
Continue using mosquitto_pub for demos while fixing gesture detection in background.

---

## Selected Path: A - Fix DetectX Model Conversion

---

## Detailed Implementation Plan

### Phase 1: Set Up YOLOv5 Environment (30 minutes)

**Location:** Create new directory for model training/export
```bash
cd ~/Documents/repos/axis/
git clone https://github.com/ultralytics/yolov5
cd yolov5
git checkout 95ebf68f92196975e53ebc7e971d0130432ad107
```

**Apply ARTPEC-9 Patch:**
```bash
curl -L https://acap-ml-models.s3.amazonaws.com/yolov5/yolov5_artpec9.patch | git apply
```

**Install Dependencies:**
```bash
pip install -r requirements.txt
```

### Phase 2: Prepare Gesture Model (depends on current status)

**Option A - If you have existing gesture.pt:**
- Copy your gesture.pt file to yolov5/ directory
- Proceed to Phase 3

**Option B - If you need to train a model:**
- Prepare dataset (images + YOLO format labels)
- Create gestures.yaml configuration
- Train: `python train.py --data gestures.yaml --weights yolov5s.pt --img 640 --epochs 50`

**Option C - Use pre-trained for testing:**
- Use yolov5s.pt temporarily to test the export process
- Replace with gesture model later

### Phase 3: Export Model with ARTPEC-9 Compatibility (10 minutes)

**Critical Export Command:**
```bash
python export.py \
  --weights gesture.pt \
  --include tflite \
  --int8 \
  --per-tensor \
  --img-size 640 \
  --batch 1
```

**Output files:**
- `gesture-int8.tflite` - The model file
- Verify file size is reasonable (typically 5-15 MB)

**Create labels.txt:**
```bash
cat > labels.txt << EOF
thumbs_up
peace
palm
EOF
```

### Phase 4: Deploy to DetectX (30 minutes)

**Locate DetectX Files:**
Need to find where DetectX model files are located. Typical locations:
- `/usr/local/packages/detectx/` on camera
- Or in DetectX source directory if building from source

**Option A - If using pre-built DetectX .eap:**
1. Extract DetectX .eap file
2. Replace model.tflite with gesture-int8.tflite
3. Replace labels.txt
4. Rebuild .eap with new model

**Option B - If building DetectX from source:**
1. Clone DetectX repo: `git clone https://github.com/pandosme/DetectX`
2. Copy gesture-int8.tflite → DetectX/app/model.tflite
3. Copy labels.txt → DetectX/app/labels.txt
4. Build DetectX ACAP
5. Deploy to camera

**Commands for camera deployment:**
```bash
# Upload DetectX ACAP with new model
curl -u root:PASSWORD \
  -F "file=@DetectX_x_x_x_aarch64.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi

# Start DetectX
curl -u root:PASSWORD \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=detectx"
```

### Phase 5: Verify Model Loading (10 minutes)

**Check DetectX logs:**
```bash
ssh root@CAMERA_IP
journalctl -u detectx -f
```

**Look for:**
- ✓ "Model loaded successfully" (or similar)
- ✓ Input tensor dimensions
- ✓ Output tensor dimensions
- ✗ NOT "TfLiteArmnnDelegate: Exception"

**If model loads successfully:**
- DetectX should start publishing MQTT messages when gestures detected

### Phase 6: Test End-to-End (15 minutes)

**Terminal 1 - Monitor MQTT:**
```bash
mosquitto_sub -h 192.168.50.141 -t "detectx/detection/#" -v
```

**Terminal 2 - Monitor Photo Booth:**
```bash
ssh root@CAMERA_IP
journalctl -u photo_booth -f
```

**Test:**
1. Position yourself in front of camera
2. Make thumbs up gesture
3. Verify MQTT message published by DetectX
4. Verify Photo Booth receives message
5. Verify photo is captured and saved

**Expected output sequence:**
```
[DetectX] Detection: thumbs_up confidence:87
[MQTT] detectx/detection/SERIAL: {"detections":[{"label":"thumbs_up","c":87,...}]}
[Photo Booth] Gesture: Detected thumbs_up (confidence: 87%)
[Photo Booth] Photo triggered by thumbs_up gesture
[Photo Booth] Photo saved: /tmp/photo_booth/photo_XXXXXX.jpg
```

---

## Troubleshooting Guide

### Issue 1: Model Still Won't Load
**Symptoms:** Same TfLiteArmnnDelegate error
**Possible causes:**
- Patch not applied correctly
- Wrong YOLOv5 commit
- Export flags incorrect

**Solution:**
1. Verify patch applied: `git log --oneline | head -5`
2. Re-run export with exact flags above
3. Check export.py output for errors

### Issue 2: Model Loads But No Detections
**Symptoms:** No MQTT messages published
**Possible causes:**
- Model input size mismatch
- Labels don't match training
- Confidence threshold too high

**Solution:**
1. Check DetectX logs for inference errors
2. Lower confidence threshold in DetectX settings
3. Verify camera view captures hands properly

### Issue 3: Photo Booth Doesn't Receive Messages
**Symptoms:** MQTT messages seen in mosquitto_sub but not Photo Booth
**Possible causes:**
- Wrong topic pattern
- Photo Booth not subscribed
- MQTT connection dropped

**Solution:**
1. Check Photo Booth logs for subscription confirmation
2. Verify topic pattern matches: `detectx/detection/#`
3. Restart Photo Booth ACAP

---

## Files to Verify/Modify

### Photo Booth ACAP:
- **No changes needed** - already configured for MQTT
- config.json already has correct broker settings
- Subscription already set to `detectx/detection/#`

### DetectX ACAP:
- **model.tflite** - Replace with gesture-int8.tflite
- **labels.txt** - Update with gesture classes
- Rebuild and redeploy

---

## Success Criteria

✓ DetectX loads model without errors
✓ DetectX publishes MQTT messages on gesture detection
✓ Photo Booth receives MQTT messages
✓ Photo Booth parses gesture type correctly
✓ Photo Booth triggers photo capture
✓ Photo saved to storage

---

## Estimated Timeline

- Phase 1: Setup (30 min)
- Phase 2: Model prep (variable, 0-8 hours depending on training needs)
- Phase 3: Export (10 min)
- Phase 4: Deploy (30 min)
- Phase 5: Verify (10 min)
- Phase 6: Test (15 min)

**Total: 2-10 hours depending on whether you need to train a model**

---

## Next Immediate Actions

1. Check if you already have a gesture.pt model file
2. If yes → proceed to Phase 1 setup
3. If no → decide: train new model or use pre-trained for testing
4. Set up YOLOv5 environment with Axis patches
5. Export model with correct flags
6. Deploy to DetectX and test

**Ready to begin when you are!**
