# Photo Booth ACAP

Camera-based intelligent photo booth that detects hand gestures to capture photos, runs ML-based people detection for smart cropping, and serves images via QR codes for easy mobile download.

**Target Camera:** Axis Q1728-LE (ARTPEC-9 / aarch64)

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│  Photo Booth ACAP                                           │
│  - FastCGI web interface at /local/photo_booth/             │
│  - MQTT subscriber for gesture detection                    │
│  - People detection for smart cropping                      │
│  - QR code generation for photo download                    │
└─────────────────────────────────────────────────────────────┘
                            ▲
                            │ MQTT messages
                            │ Topic: axis/event/+/tns1:CameraApplicationPlatform/...
                            │
┌─────────────────────────────────────────────────────────────┐
│  HandGestures ACAP (separate install)                       │
│  - ML-based hand gesture detection                          │
│  - Publishes gesture events via camera event system/MQTT    │
│  - Runs on ARTPEC-9 DLPU                                    │
└─────────────────────────────────────────────────────────────┘
                            ▲
                            │ Video frames
                            │
┌─────────────────────────────────────────────────────────────┐
│  Axis Q1728-LE Camera                                       │
│  - 4K video capture                                         │
│  - ARTPEC-9 chip with DLPU                                  │
└─────────────────────────────────────────────────────────────┘
```

## Dependencies

### 1. HandGestures ACAP

Download and install the HandGestures ACAP from Axis:
- **Download:** [Axis ACAP Computer Vision Examples](https://github.com/AxisCommunications/acap-computer-vision-sdk-examples) or Axis developer resources
- Install via camera web interface: Apps → Add app → Upload .eap file

### 2. MQTT Broker

Photo Booth subscribes to MQTT messages for gesture events. You need an MQTT broker accessible from the camera.

**Option A: Install Mosquitto on a server/PC**
```bash
# Ubuntu/Debian
sudo apt update
sudo apt install mosquitto mosquitto-clients

# Start and enable service
sudo systemctl enable mosquitto
sudo systemctl start mosquitto

# Test broker is running
mosquitto_sub -h localhost -t "test" &
mosquitto_pub -h localhost -t "test" -m "hello"
```

**Option B: Run Mosquitto in Docker**
```bash
docker run -d --name mosquitto -p 1883:1883 eclipse-mosquitto:2
```

Update `config.json` with your broker's IP address.

## Build & Deploy

### Build the ACAP
```bash
# Build ACAP package (from photo-booth-acap directory)
docker build -t photo-booth:1.1 .

# Extract .eap package from Docker image
docker cp $(docker create photo-booth:1.1):/opt/app/Photo_Booth_1_1_0_aarch64.eap .
```

### Deploy to Camera
```bash
# Upload Photo Booth ACAP
curl -u root:PASSWORD \
  -F "file=@Photo_Booth_1_1_0_aarch64.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi

# Start application
curl -u root:PASSWORD \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=photo_booth"
```

### Pre-built Package

A pre-built `.eap` file is included in this repository for convenience:
- `Photo_Booth_1_1_0_aarch64.eap`

## Configuration

Configuration is stored in `app/config.json`:

```json
{
  "gesture_detection": {
    "enabled": true,
    "confidence_threshold": 0.50,
    "debounce_seconds": 5,
    "detection_fps": 10,
    "mqtt_broker": "192.168.1.100",  // <-- Update this!
    "mqtt_port": 1883
  },
  "people_detection": {
    "enabled": true,
    "auto_crop": true,
    "min_crop_width": 1280,
    "min_crop_height": 720,
    "padding_percent": 10,
    "max_people_count": 10
  },
  "storage": {
    "max_storage_mb": 100,
    "expiry_minutes": 10,
    "cleanup_interval_seconds": 60,
    "delete_after_download": false
  },
  "webserver": {
    "port": 8080,
    "enable_cors": true
  },
  "camera": {
    "width": 3840,
    "height": 2160,
    "framerate": 10
  }
}
```

### Key Settings

| Setting | Description |
|---------|-------------|
| `mqtt_broker` | IP address of your MQTT broker |
| `confidence_threshold` | Minimum confidence (0.0-1.0) for gesture detection |
| `debounce_seconds` | Cooldown between photo triggers |
| `auto_crop` | Enable smart cropping around detected people |
| `expiry_minutes` | How long photos are kept before cleanup |

## Supported Gestures

| Gesture | Labels Recognized | Action |
|---------|-------------------|--------|
| Thumbs up | `thumbs_up`, `like`, `Thumbs up`, `Thumbs Up` | Trigger photo |
| Peace sign | `peace`, `Peace`, `two` | Trigger photo |
| Palm/Stop | `palm`, `stop`, `Stop`, `Palm`, `five` | Trigger photo |

The Photo Booth ACAP supports multiple label formats for compatibility with different gesture detection models (HandGestures ACAP, custom YOLOv5 models, etc.).

## API Endpoints

| Endpoint | Description |
|----------|-------------|
| `http://CAMERA_IP/local/photo_booth/` | Web UI with photo gallery |
| `http://CAMERA_IP:8080/status` | Application status |
| `http://CAMERA_IP:8080/api/capture` | Manual photo capture |

## Testing

### Check Application Status
```bash
curl http://CAMERA_IP:8080/status
```

### Manual Photo Capture
```bash
curl http://CAMERA_IP:8080/api/capture
```

### Test Gesture Detection (without HandGestures ACAP)
```bash
# Simulate a gesture detection via MQTT
mosquitto_pub -h BROKER_IP -t "axis/event/test" \
  -m '{"detections":[{"label":"thumbs_up","c":85,"x":274,"y":224,"w":180,"h":104}]}'
```

### Monitor MQTT Messages
```bash
mosquitto_sub -h BROKER_IP -t "#" -v
```

## Troubleshooting

### Photo Booth doesn't trigger on gestures

1. **Check MQTT connection:** Verify the broker IP in `config.json` is correct
2. **Check HandGestures ACAP:** Make sure it's installed and running on the camera
3. **Check confidence threshold:** Lower `confidence_threshold` if gestures aren't being detected
4. **Check debounce:** Wait for `debounce_seconds` between gestures

### Can't access web UI

1. Verify the application is running:
   ```bash
   curl -u root:PASSWORD \
     "http://CAMERA_IP/axis-cgi/applications/list.cgi"
   ```
2. Check if port 8080 is accessible from your network

### View Application Logs

```bash
ssh root@CAMERA_IP
journalctl -u photo_booth -f
```

## Project Structure

```
photo-booth-acap/
├── app/                    # Source code
│   ├── main.c              # Application entry point
│   ├── webserver.c         # FastCGI web server
│   ├── image_handler.c     # Photo capture and processing
│   ├── gesture_detector.c  # MQTT gesture subscription
│   ├── mqtt_client_simple.c # MQTT client implementation
│   ├── people_counter.c    # People detection for cropping
│   ├── storage_manager.c   # Photo storage and cleanup
│   ├── qr_generator.c      # QR code generation
│   ├── config.c            # Configuration loading
│   └── config.json         # Default configuration
├── Dockerfile              # Build configuration
├── .gitignore              # Git ignore rules
└── README.md               # This file
```

## License

See `app/LICENSE` for license information.
