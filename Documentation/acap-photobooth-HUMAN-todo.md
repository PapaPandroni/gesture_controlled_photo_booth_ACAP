# ACAP Photo Booth - Your To-Do List

## Overview

This document outlines what YOU need to do to get the photo booth running. The specification files (`acap-photobooth-spec.md` and `acap-photobooth-spec-part2.md`) contain everything Claude Code needs to generate the actual code.

---

## Step 1: Hardware Setup

### Camera Configuration
- [ ] Connect AXIS Q1728 camera to the guest network
- [ ] Access camera web interface: `http://<camera-ip>`
- [ ] Set a **static IP address** (recommended: `192.168.1.100` or similar)
- [ ] Enable SSH access (System → Plain config → Network → SSH)
- [ ] Note down your root password

### Network Requirements
- [ ] Camera and user phones must be on the **same network subnet**
- [ ] Port 8080 must be accessible (no firewall blocking)
- [ ] Test: Can you ping the camera from your phone?

---

## Step 2: Development Machine Setup

### Install Docker
```bash
# Check if Docker is installed
docker --version

# If not installed, install it:
# Ubuntu/Debian: sudo apt install docker.io
# Mac: Download Docker Desktop from docker.com
# Windows: Download Docker Desktop from docker.com
```

### Pull AXIS ACAP SDK
```bash
docker pull axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04
```

### Verify SDK Works
```bash
docker run --rm axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04 echo "SDK OK"
```

---

## Step 3: Generate Code with Claude Code

### Give Claude Code These Files
1. `acap-photobooth-spec.md` (Part 1)
2. `acap-photobooth-spec-part2.md` (Part 2)

### Prompt for Claude Code
```
I want to build an ACAP application for an AXIS camera. 
I have a detailed specification in two files.

Please:
1. Create the project directory structure
2. Implement each phase from the specification
3. Start with the basic version (no ML/TFLite) so we can test quickly

Let's begin with Phase 1: Project Structure & Build System.
```

### Expected Output
Claude Code should create:
```
photo-booth-acap/
├── app/
│   ├── manifest.json
│   ├── main.c
│   ├── webserver.c / .h
│   ├── image_handler.c / .h
│   ├── storage_manager.c / .h
│   ├── qr_generator.c / .h
│   ├── config.c / .h
│   ├── utils.c / .h
│   ├── gesture_detector.c / .h
│   └── people_counter.c / .h
├── web/
│   ├── index.html
│   ├── download.html
│   └── style.css
├── models/
│   └── (empty for now)
├── Makefile
├── Dockerfile
├── config.json
└── README.md
```

---

## Step 4: Build the Application

### Enter SDK Container
```bash
cd photo-booth-acap
docker run --rm -it -v $(pwd):/opt/app \
  axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04
```

### Build Inside Container
```bash
cd /opt/app
make clean
make
make package
```

### Expected Output
```
photo_booth_1_0_0_armv7hf.eap
```

### If Build Fails
- Read error messages carefully
- Common issues:
  - Missing header files → Check include paths
  - Undefined references → Check library linking in Makefile
  - Syntax errors → Fix C code
- Ask Claude Code to fix the specific error

---

## Step 5: Deploy to Camera

### Upload Application
```bash
# Replace CAMERA_IP and PASSWORD with your values
curl -u root:PASSWORD \
  -F "file=@photo_booth_1_0_0_armv7hf.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi
```

### Start Application
```bash
curl -u root:PASSWORD \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=photo_booth"
```

### Alternative: Use Web Interface
1. Open `http://CAMERA_IP` in browser
2. Go to **Apps** (or System → Applications)
3. Click **Add app** → Upload the .eap file
4. Click **Start**

---

## Step 6: Test the Application

### Check Status
```bash
# Should return JSON with status info
curl http://CAMERA_IP:8080/status
```

Expected response:
```json
{"status":"running","current_image":null,"image_count":0,"storage_used_mb":0.0}
```

### Trigger Manual Capture
```bash
curl http://CAMERA_IP:8080/api/capture
```

### Open in Browser
```
http://CAMERA_IP:8080/
```

### Test Full Flow
1. Open `http://CAMERA_IP:8080/` on a computer
2. Trigger capture via `/api/capture`
3. Page should redirect to download page with QR code
4. Scan QR code with your phone
5. Download the photo

### View Logs (if something goes wrong)
```bash
ssh root@CAMERA_IP
logread -f | grep photo_booth
```

---

## Step 7: Display Setup (For Showing QR Codes)

### Option A: Tablet/Raspberry Pi (Recommended)
1. Connect tablet or Raspberry Pi to same network
2. Open browser in kiosk/fullscreen mode
3. Navigate to `http://CAMERA_IP:8080/`
4. The page auto-updates when new photos are taken

### Option B: Raspberry Pi Kiosk Setup
```bash
# On Raspberry Pi, create autostart script
sudo nano /etc/xdg/lxsession/LXDE-pi/autostart

# Add this line:
@chromium-browser --kiosk --incognito http://CAMERA_IP:8080/
```

### Option C: Any Computer with Browser
- Just open `http://CAMERA_IP:8080/` in fullscreen mode (F11)

---

## Step 8: Add ML Features (Optional)

### Skip This Initially!
The app works without ML. You can trigger captures manually via:
- Web interface button
- API call: `curl http://CAMERA_IP:8080/api/capture`
- Add a physical button connected to a simple HTTP trigger

### If You Want Gesture Detection Later

#### Get Hand Gesture Model
1. Go to [Teachable Machine](https://teachablemachine.withgoogle.com/)
2. Train a model to recognize "open palm"
3. Export as TensorFlow Lite
4. Place in `models/hand_gesture.tflite`

#### Get People Detection Model
1. Download MobileNet SSD from [TensorFlow Hub](https://tfhub.dev/)
2. Convert to TFLite if needed
3. Place in `models/person_detection.tflite`

#### Rebuild with TFLite
```bash
# In Makefile, the USE_TFLITE flag enables ML
make clean
make USE_TFLITE=1
make package
```

---

## Quick Reference

### Important URLs
| URL | Purpose |
|-----|---------|
| `http://CAMERA_IP/` | Camera admin interface |
| `http://CAMERA_IP:8080/` | Photo booth web interface |
| `http://CAMERA_IP:8080/status` | JSON status |
| `http://CAMERA_IP:8080/api/capture` | Trigger capture |

### Important Commands
```bash
# Build
docker run --rm -v $(pwd):/opt/app axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04 \
  bash -c "cd /opt/app && make clean && make && make package"

# Deploy
curl -u root:PASS -F "file=@photo_booth_1_0_0_armv7hf.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi

# Start
curl -u root:PASS \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=photo_booth"

# Stop
curl -u root:PASS \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=stop&package=photo_booth"

# Remove
curl -u root:PASS \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=remove&package=photo_booth"

# Logs
ssh root@CAMERA_IP "logread | grep photo_booth"
```

---

## Suggested Timeline

| Day | Goal |
|-----|------|
| Day 1 | Camera setup + Docker + SDK working |
| Day 2 | Claude Code generates project, first build attempt |
| Day 3 | Fix build errors, successful deployment |
| Day 4 | Test full flow, display setup |
| Day 5 | Polish, add ML if desired |

---

## Troubleshooting

### Build Errors
- **"vdo-stream.h not found"**: SDK not properly configured
- **"undefined reference to MHD_"**: libmicrohttpd not linked
- **"undefined reference to QRcode_"**: libqrencode not linked

### Runtime Errors
- **App won't start**: Check logs with `logread`
- **Port 8080 not accessible**: Firewall or manifest issue
- **Images not saving**: Check `/tmp/photo-booth/` permissions

### Camera Issues
- **Can't SSH**: Enable SSH in camera settings
- **Can't access web**: Check IP address and network

---

## Files You Should Have

After completing this guide:

```
photo-booth-acap/
├── app/                          # Source code
├── web/                          # HTML/CSS templates
├── models/                       # ML models (optional)
├── Makefile
├── Dockerfile
├── config.json
├── photo_booth_1_0_0_armv7hf.eap # Built package
└── README.md
```

---

## Next Steps After Basic Version Works

1. **Add physical trigger button** - Wire a button to send HTTP request
2. **Customize styling** - Edit `web/style.css` with your branding
3. **Add countdown before capture** - Visual feedback for users
4. **Add sound effects** - Beep on capture
5. **Add gesture detection** - Hands-free operation
6. **Add filters/effects** - Post-process images

---

*Good luck! Start simple, iterate, and have fun!*
