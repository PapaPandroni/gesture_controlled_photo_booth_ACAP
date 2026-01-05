# ACAP Photo Booth - Project Handoff

**Last Updated:** 2026-01-05
**Target Camera:** Axis Q1728 / Q1728-LE (ARTPEC-9, aarch64)
**Current Package:** Photo_Booth_1_0_0_aarch64.eap (13KB)

---

## Project Status: Phase 6 Complete (QR Code Generation)

### Completed Phases

#### Phase 1: Project Structure ✓
- Docker build pipeline configured for ACAP SDK 12.7.0
- Manifest, Makefile, Dockerfile set up
- **Critical Fix:** Changed from armv7hf → aarch64 for ARTPEC-9 chip

#### Phase 2: Configuration System ✓
- `app/config.h` & `app/config.c` implemented
- JSON parsing with libjansson
- Validation for gesture, people detection, storage, and web server settings

#### Phase 3: Utility Functions ✓
- `app/utils.h` & `app/utils.c` implemented
- Timestamp generation, directory operations, file management

#### Phase 4: Storage Management ✓
- `app/storage_manager.h` & `app/storage_manager.c` implemented
- Photo storage in `/tmp/photo_booth`
- Time-based expiry (default 10 minutes)
- Quota enforcement with LRU deletion

#### Phase 5: Image Capture ✓
- `app/image_handler.h` & `app/image_handler.c` implemented
- VDO API integration for direct JPEG capture
- GLib/GObject framework for stream management

#### Phase 6: QR Code Generation ✓
- `app/qr_generator.h` & `app/qr_generator.c` implemented
- **Custom implementation** (no external dependencies)
- QR Version 2 (25×25 modules), up to 29 character URLs
- Reed-Solomon error correction (Level L)
- **SVG output format** for web compatibility

---

## Key Technical Decisions

### 1. Architecture: aarch64
- Q1728 uses ARTPEC-9 SoC (64-bit ARM Cortex-A53)
- Package must be built for aarch64, not armv7hf

### 2. QR Code Implementation
- **Decision:** Custom C implementation instead of libqrencode
- **Reason:** Avoided cross-compilation issues with external libraries
- **Output:** SVG format (renders in browsers, no PNG dependencies)
- **Limitation:** URLs limited to ~29 characters (can extend to Version 3 if needed)

### 3. Build Environment
- Docker-based cross-compilation
- ACAP Native SDK 12.7.0
- Compiler: aarch64-linux-gnu-gcc

---

## Current Build Status

**Successful Build:**
```bash
docker build -t photo-booth:1.0 .
```

**Package Location:**
```
photo-booth-acap/Photo_Booth_1_0_0_aarch64.eap (13KB)
```

**Warnings (non-critical):**
- `main.c`: Unused argc/argv parameters (placeholder main)
- `storage_manager.c`: strncpy truncation warnings (intentional)

---

## Next Steps: Remaining Phases

### Phase 7: Web Server (Next)
- Implement `webserver.h` & `webserver.c`
- Use libmicrohttpd for HTTP server
- Serve captured photos and QR codes
- REST API endpoints for photo access
- Update Makefile: `LDLIBS += -lmicrohttpd`

### Phase 8: ML Detection Stubs
- Implement `gesture_detector.h` & `gesture_detector.c`
- Implement `people_counter.h` & `people_counter.c`
- Create placeholder interfaces (actual ML models TBD)
- Optional: TensorFlow Lite integration

### Phase 9: Main Application
- Implement `main.c` - integrate all components
- Event loop for gesture detection
- Trigger photo capture on gesture
- Generate QR code and serve via web server
- Configuration loading and lifecycle management

---

## File Structure

```
photo-booth-acap/
├── Dockerfile                    # aarch64 build config
├── app/
│   ├── manifest.json             # ACAP package metadata (schema 1.8.0)
│   ├── Makefile                  # Build configuration
│   ├── LICENSE                   # MIT License
│   ├── config.json               # Runtime configuration
│   ├── main.c                    # Main application (placeholder)
│   ├── config.{h,c}              # Phase 2: Configuration system
│   ├── utils.{h,c}               # Phase 3: Utilities
│   ├── storage_manager.{h,c}     # Phase 4: Photo storage
│   ├── image_handler.{h,c}       # Phase 5: Camera capture (VDO)
│   ├── qr_generator.{h,c}        # Phase 6: QR code (custom)
│   ├── webserver.{h,c}           # Phase 7: TODO
│   ├── gesture_detector.{h,c}    # Phase 8: TODO
│   └── people_counter.{h,c}      # Phase 8: TODO
└── Photo_Booth_1_0_0_aarch64.eap # Built package
```

---

## Important Notes

### Dependencies (Current)
- **libjansson**: JSON parsing (config)
- **VDO stream**: Camera API
- **GLib/GObject**: ACAP framework
- **Standard libs**: pthread, math

### Dependencies (Upcoming)
- **libmicrohttpd**: Web server (Phase 7)
- **TensorFlow Lite** (optional): ML models (Phase 8)

### Testing Notes
- No functional testing yet - infrastructure only
- Phase 9 will enable end-to-end testing
- Deployment: Upload .eap to camera via http://CAMERA_IP/#settings/apps

### Known Limitations
- QR code max URL length: 29 characters (Version 2)
- Storage location: /tmp (cleared on reboot)
- No HTTPS support yet (webserver phase)

---

## Quick Start (When Resuming)

1. **Build package:**
   ```bash
   cd photo-booth-acap
   docker build -t photo-booth:1.0 .
   docker cp $(docker create photo-booth:1.0):/opt/app/Photo_Booth_1_0_0_aarch64.eap .
   ```

2. **Continue with Phase 7:**
   - Implement webserver.h/webserver.c using libmicrohttpd
   - Add `-lmicrohttpd` to Makefile
   - Create endpoints for photo serving and QR code display

3. **Reference Documentation:**
   - Main spec: `Documentation/acap-photobooth-spec.md`
   - Extended spec: `Documentation/acap-photobooth-spec-part2.md`

---

## Questions for Next Session

1. **Web Server Design:**
   - Port number preference?
   - URL structure for photos? (e.g., `/photo/{timestamp}`)
   - Serve QR codes as SVG or embed in HTML?

2. **ML Models:**
   - Use pre-trained models or train custom?
   - Gesture detection confidence threshold?
   - People detection: count vs. bounding boxes?

3. **Deployment:**
   - Test on actual Q1728 hardware?
   - Network configuration (static IP, mDNS)?

---

**Ready to continue with Phase 7: Web Server Implementation**
