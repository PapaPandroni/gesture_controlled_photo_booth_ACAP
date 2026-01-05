# ACAP Photo Booth Application

Camera-based intelligent photo booth that detects hand gestures to capture photos, runs ML-based people detection for smart cropping, and serves images via QR codes for easy mobile download.

## Build Commands

```bash
# Build ACAP package (from photo-booth-acap directory)
docker build --build-arg ARCH=armv7hf -t photo-booth:1.0 .

# Extract .eap package from Docker image
docker cp $(docker create photo-booth:1.0):/opt/app/Photo_Booth_1_0_0_armv7hf.eap .

# Output: Photo_Booth_1_0_0_armv7hf.eap

# Deploy to camera:
curl -u root:PASSWORD \
  -F "file=@Photo_Booth_1_0_0_armv7hf.eap" \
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