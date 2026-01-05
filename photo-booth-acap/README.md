# ACAP Photo Booth Application

Camera-based intelligent photo booth that detects hand gestures to capture photos, runs ML-based people detection for smart cropping, and serves images via QR codes for easy mobile download.

**Target Camera:** Axis Q1728-LE (ARTPEC-9 / aarch64)

## Build Commands

```bash
# Build ACAP package (from photo-booth-acap directory)
# Default architecture is aarch64 for ARTPEC-9 cameras (Q1728-LE)
docker build -t photo-booth:1.0 .

# Or explicitly specify architecture:
docker build --build-arg ARCH=aarch64 -t photo-booth:1.0 .

# Extract .eap package from Docker image
docker cp $(docker create photo-booth:1.0):/opt/app/Photo_Booth_1_0_0_aarch64.eap .

# Output: Photo_Booth_1_0_0_aarch64.eap

# Deploy to camera:
curl -u root:PASSWORD \
  -F "file=@Photo_Booth_1_0_0_aarch64.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi

# Start application:
curl -u root:PASSWORD \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=photo_booth"
```

## Testing

```bash
# Check status
curl http://CAMERA_IP:8080/status

# Manual capture
curl http://CAMERA_IP:8080/api/capture
```