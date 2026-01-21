# Gesture Model Deployment - Status & Next Steps

**Date:** 2026-01-17 (updated)
**Status:** Blocked - model inference issue on camera

**Last session:** Tested both DLPU and CPU backends. DLPU produces garbage output. CPU runs without false positives but doesn't detect actual gestures.

---

## Summary

The gesture detection model was trained successfully but does not work correctly when deployed to the ARTPEC-9 camera. The issue appears to be model format/export compatibility with the Axis LAROD runtime.

---

## What We Have

### Trained Model
- **Location:** `/home/peremil/Documents/repos/axis/gesture-model/models/gesture_model_artpec9/`
- **Type:** YOLOv5n, TFLite INT8 quantized
- **Classes:** like, ok, peace, stop, no_gesture (5 total)
- **Input:** 640x640x3 UINT8
- **Output:** 25200 boxes x 10 values

### Quantization Parameters (from model inspection)
- **Input:** scale=0.00392157 (1/255), zero_point=0
- **Output:** scale=0.00914945, zero_point=2

### Photo Booth ACAP
- Working correctly, waiting for MQTT gesture messages
- Triggers on: like, peace, stop (palm)

---

## What We Tested

### Test 1: DLPU Backend (`a9-dlpu-tflite`)
**Result:** FAILED - Grid of false detections everywhere

The model produced hundreds of high-confidence detections covering the entire frame in a grid pattern. All classes detected simultaneously with 90%+ confidence on furniture, walls, etc.

This indicates the DLPU is misinterpreting the model output format.

### Test 2: CPU Backend (`cpu-tflite`)
**Result:** PARTIAL - Runs but doesn't recognize gestures

- No more grid of false detections (major improvement!)
- Occasional "no_gesture" detections at edges of frame
- Actual hand gestures (thumbs up, peace, palm) NOT recognized
- No photos triggered

Sample MQTT output:
```json
{"detections":[{"label":"no_gesture","c":50,"x":567,"y":768,"w":54,"h":91}]}
{"detections":[{"label":"no_gesture","c":66,"x":567,"y":768,"w":54,"h":91}]}
```

This indicates the model IS running and producing some output, but it's not detecting actual gestures in the frame.

### Test 3: Local Python TFLite Interpreter
**Result:** WORKS CORRECTLY

Running the same model on the development machine:
- Blank/random images: objectness = 0 (correct, no detections)
- Model structure verified: [1, 25200, 10] output shape

---

## Root Cause Analysis

The model works correctly on the local TFLite interpreter but fails on the camera's LAROD runtime (both DLPU and CPU backends). This suggests:

1. **ARTPEC-9 patch may not have been applied** - The Kaggle training notebook has the patch command, but it may have failed silently (curl/git errors don't stop notebook execution)

2. **Output format incompatibility** - Standard YOLOv5 TFLite export may use a different output layout than what Axis's LAROD expects

3. **Quantization handling differs** - The camera's TFLite interpreter may handle INT8 quantization differently than standard TFLite

---

## Configuration Files Updated

### DetectX model.json (current state)
```json
{
  "modelWidth": 640,
  "modelHeight": 640,
  "quant": 0.00914945,
  "zeroPoint": 2,
  "boxes": 25200,
  "classes": 5,
  "objectness": 0.25,
  "nms": 0.45,
  "path": "model/model.tflite",
  "videoWidth": 800,
  "videoHeight": 600,
  "videoAspect": "4:3",
  "chip": "cpu-tflite",
  "labels": ["like", "ok", "peace", "stop", "no_gesture"]
}
```

---

## Next Steps (Priority Order)

### Option A: Verify ARTPEC-9 Patch (Recommended)
Re-run training with explicit verification that the patch was applied:

1. In Colab/Kaggle, after applying the patch, add verification:
   ```python
   # Verify patch was applied
   !git diff HEAD~1 --stat  # Should show modified files
   !grep -r "per_tensor" export.py  # Should find the patch changes
   ```

2. Check export.py for the `--per-tensor` flag implementation (added by patch)

3. Re-export the model and verify output format

### Option B: Test with Known-Working Model
1. Download an Axis example YOLOv5 model that's known to work with DetectX
2. Deploy it to verify the DetectX/LAROD pipeline works
3. Compare the model format/structure with our gesture model

### Option C: Use Float32 Model (Slower but simpler)
1. Export model without INT8 quantization
2. Use CPU backend (will be slower but avoids quantization issues)
3. Test if gesture recognition works

### Option D: Debug LAROD Output
1. Add debug logging to DetectX Model.c to print raw output values
2. Compare with Python interpreter output
3. Identify exactly where the interpretation diverges

---

## Files Reference

| Component | Location |
|-----------|----------|
| Trained model | `/home/peremil/Documents/repos/axis/gesture-model/models/gesture_model_artpec9/` |
| DetectX source | `/home/peremil/Documents/repos/axis/DetectX/` |
| Photo Booth source | `/home/peremil/Documents/repos/axis/photobooth/photo-booth-acap/` |
| Colab notebook | `/home/peremil/Documents/repos/axis/gesture-model/gesture_training_colab.ipynb` |
| Kaggle notebook | `/home/peremil/Documents/repos/axis/gesture-model/gesture_training_kaggle.ipynb` |

---

## Key Learnings

1. **Quantization parameters differ for input vs output** - Must inspect the actual TFLite model to get correct output dequantization values

2. **ARTPEC-9 requires specific model format** - Standard YOLOv5 export is not directly compatible

3. **Local testing doesn't guarantee camera compatibility** - The LAROD runtime behaves differently than standard TFLite

4. **The patch is critical** - The ARTPEC-9 patch modifies the export process to produce compatible output format

5. **CPU backend is more stable** - While DLPU produced garbage output, CPU at least runs without false positive flood

---

## Conclusion

The model trains correctly and works in local Python TFLite testing, but fails on camera hardware. The CPU backend is partially working (no false positives) but doesn't detect actual gestures. The DLPU backend is completely broken (detects everything as gestures).

**Most likely cause:** The ARTPEC-9 export patch was not applied during training, resulting in a model format incompatible with Axis's LAROD runtime.

**Recommended next session:**
1. Re-run training with explicit patch verification
2. OR test with a known-working Axis YOLOv5 model to verify the DetectX pipeline
3. Compare model structures to identify the format difference
