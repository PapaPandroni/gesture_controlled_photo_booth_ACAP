# ACAP Photo Booth Application - Claude Code Development Specification

## Executive Summary

**Project**: Photo Booth ACAP for AXIS Q1728 Camera  
**Goal**: Camera-based intelligent photo booth that detects hand gestures to capture photos, runs ML-based people detection for smart cropping, and serves images via QR codes for easy mobile download.  
**Network**: Camera and user devices share the same AXIS guest WiFi network segment.  
**Platform**: ACAP Native SDK (C language)

---

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                      AXIS Q1728 Camera                          │
│  ┌──────────────────────────────────────────────────────────┐  │
│  │                    ACAP Application                       │  │
│  │                                                           │  │
│  │  ┌─────────────┐  ┌─────────────┐  ┌─────────────────┐  │  │
│  │  │   Gesture   │  │   People    │  │   Web Server    │  │  │
│  │  │  Detection  │  │  Detection  │  │  (libmicrohttpd)│  │  │
│  │  │  (TFLite)   │  │  & Cropping │  │     :8080       │  │  │
│  │  └──────┬──────┘  └──────┬──────┘  └────────┬────────┘  │  │
│  │         │                │                   │           │  │
│  │  ┌──────┴────────────────┴───────────────────┴────────┐  │  │
│  │  │                 Main Control Loop                   │  │  │
│  │  │  • VDO Stream for video/image capture              │  │  │
│  │  │  • Storage Manager (cleanup, expiry)               │  │  │
│  │  │  • QR Code Generator (libqrencode)                 │  │  │
│  │  │  • Config Manager                                   │  │  │
│  │  └────────────────────────────────────────────────────┘  │  │
│  └──────────────────────────────────────────────────────────┘  │
│                              │                                  │
│                    /tmp/photo-booth/                           │
│                    ├── images/         (captured JPEGs)        │
│                    ├── metadata/       (JSON files)            │
│                    └── qr/             (QR code PNGs)          │
└─────────────────────────────────────────────────────────────────┘
                               │
                               │ Guest WiFi Network (HTTP:8080)
                               ▼
                    ┌─────────────────────┐
                    │   📱 User Phones    │
                    │   Scan QR → Open    │
                    │   Download Page     │
                    └─────────────────────┘
```

---

## User Flow (Step by Step)

1. **Attendee approaches camera** → Gesture detection loop runs continuously at ~10 FPS
2. **Attendee raises open palm** → ML model detects gesture with confidence > 0.75
3. **Debounce check passes** → Ensures 5+ seconds since last capture
4. **High-res photo captured** → VDO API captures 1920×1080 JPEG
5. **People detection runs** → ML identifies bounding boxes of all people
6. **Smart crop applied** → Image cropped to encompass all people + padding
7. **UUID generated** → Unique identifier for this capture
8. **Metadata saved** → JSON file with timestamp, expiry, people count
9. **QR code generated** → Points to `http://<camera-ip>:8080/download/<uuid>`
10. **Web interface updated** → Current image UUID set for display
11. **User scans QR** → Opens download page on mobile browser
12. **User downloads photo** → JPEG served with download headers
13. **Auto-cleanup** → Image deleted after 10 minutes (configurable)

---

## Development Prerequisites

### Host Machine Requirements

```bash
# Docker installed and running
docker --version

# Pull AXIS ACAP SDK
docker pull axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04
```

### Camera Requirements

- Model: AXIS Q1728-LE (or compatible ACAP4 camera)
- Firmware: AXIS OS 11.x or later
- Network: Static IP on guest network (e.g., 192.168.1.100)
- Access: SSH enabled, root credentials known

### Network Requirements

- Camera and user phones on same network subnet
- Port 8080 accessible from guest network to camera
- No firewall blocking HTTP traffic on this port

---

## Phase 1: Project Structure & Build System

### Task 1.1: Create Directory Structure

Create exactly this structure:

```
photo-booth-acap/
├── app/
│   ├── manifest.json          # ACAP package manifest
│   ├── main.c                 # Application entry point
│   ├── webserver.c            # HTTP server implementation
│   ├── webserver.h
│   ├── image_handler.c        # VDO stream & capture
│   ├── image_handler.h
│   ├── gesture_detector.c     # TFLite gesture detection
│   ├── gesture_detector.h
│   ├── people_counter.c       # Person detection & cropping
│   ├── people_counter.h
│   ├── qr_generator.c         # QR code creation
│   ├── qr_generator.h
│   ├── storage_manager.c      # File management & cleanup
│   ├── storage_manager.h
│   ├── config.c               # Configuration loading
│   ├── config.h
│   ├── utils.c                # Helper functions
│   └── utils.h
├── models/
│   ├── hand_gesture.tflite    # Gesture detection model
│   └── person_detection.tflite # People detection model
├── web/
│   ├── index.html             # Status/waiting page
│   ├── download.html          # Photo download page
│   └── style.css              # Styling
├── Makefile                   # Build configuration
├── Dockerfile                 # SDK container setup
├── config.json                # Runtime configuration
└── README.md                  # Documentation
```

### Task 1.2: manifest.json

**File**: `app/manifest.json`

```json
{
  "schemaVersion": "1.3",
  "acapPackageConf": {
    "setup": {
      "appName": "photo_booth",
      "friendlyName": "Photo Booth",
      "vendor": "Custom",
      "embeddedSdkVersion": "3.0",
      "vendorUrl": "https://example.com",
      "runMode": "respawn",
      "version": "1.0.0"
    },
    "configuration": {
      "httpConfig": [
        {
          "access": "viewer",
          "name": "photobooth",
          "port": 8080,
          "protocol": "http"
        }
      ]
    }
  }
}
```

**Important fields**:
- `appName`: Internal name, no spaces, lowercase
- `runMode`: "respawn" = auto-restart on crash
- `httpConfig`: Registers port 8080 with camera

### Task 1.3: Dockerfile

**File**: `Dockerfile`

```dockerfile
ARG ARCH=armv7hf
ARG REPO=axisecp
ARG SDK_VERSION=1.15
ARG UBUNTU_VERSION=24.04

FROM ${REPO}/acap-native-sdk:${SDK_VERSION}-${ARCH}-ubuntu${UBUNTU_VERSION}

# Install additional libraries needed for cross-compilation
RUN apt-get update && apt-get install -y \
    libmicrohttpd-dev \
    libqrencode-dev \
    libjpeg-dev \
    libpng-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/app
COPY . .

# Default: open shell for manual build commands
CMD ["/bin/bash"]
```

### Task 1.4: Makefile

**File**: `Makefile`

```makefile
PROG     = photo_booth
SRCS     = app/main.c \
           app/webserver.c \
           app/image_handler.c \
           app/gesture_detector.c \
           app/people_counter.c \
           app/qr_generator.c \
           app/storage_manager.c \
           app/config.c \
           app/utils.c

OBJS     = $(SRCS:.c=.o)

# AXIS SDK packages
PKGS     = gio-2.0 glib-2.0 vdostream

# Libraries
LDLIBS   += -lmicrohttpd -lqrencode -ljpeg -lpng -lpthread -lm
LDLIBS   += $(shell PKG_CONFIG_PATH=$(PKG_CONFIG_PATH) pkg-config --libs $(PKGS))

# Compiler flags
CFLAGS   += -Wall -Wextra -O2
CFLAGS   += $(shell PKG_CONFIG_PATH=$(PKG_CONFIG_PATH) pkg-config --cflags $(PKGS))
CFLAGS   += -I./app

# Optional TensorFlow Lite
ifdef USE_TFLITE
LDLIBS   += -ltensorflowlite_c
CFLAGS   += -DUSE_TFLITE
endif

.PHONY: all clean package

all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f $(PROG) $(OBJS) *.eap

package: $(PROG)
	cp $(PROG) app/
	eap-create app/
```

### Task 1.5: Build Commands

```bash
# Start SDK container (from project root)
docker run --rm -it \
  -v $(pwd):/opt/app \
  axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04

# Inside container:
cd /opt/app
make clean
make
make package
# Output: photo_booth_1_0_0_armv7hf.eap

# Deploy to camera (from host):
curl -u root:PASSWORD \
  -F "file=@photo_booth_1_0_0_armv7hf.eap" \
  http://CAMERA_IP/axis-cgi/applications/upload.cgi

# Start application:
curl -u root:PASSWORD \
  "http://CAMERA_IP/axis-cgi/applications/control.cgi?action=start&package=photo_booth"
```

---

## Phase 2: Configuration System

### Task 2.1: config.json (Runtime Configuration)

**File**: `config.json`

```json
{
  "gesture_detection": {
    "enabled": true,
    "confidence_threshold": 0.75,
    "debounce_seconds": 5,
    "detection_fps": 10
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
  }
}
```

### Task 2.2: config.h

**File**: `app/config.h`

```c
#ifndef CONFIG_H
#define CONFIG_H

// Load config from JSON file (returns 0 on success)
int config_load(const char* filepath);

// Load default values
void config_load_defaults(void);

// Cleanup
void config_cleanup(void);

// Gesture detection getters
int config_get_gesture_enabled(void);
void config_set_gesture_enabled(int enabled);
float config_get_gesture_threshold(void);
int config_get_debounce_ms(void);
int config_get_detection_interval_us(void);

// People detection getters
int config_get_people_detection_enabled(void);
void config_set_people_detection_enabled(int enabled);
int config_get_auto_crop_enabled(void);
int config_get_min_crop_width(void);
int config_get_min_crop_height(void);
int config_get_crop_padding_percent(void);
int config_get_max_people_count(void);

// Storage getters
int config_get_max_storage_mb(void);
int config_get_expiry_minutes(void);
int config_get_cleanup_interval_sec(void);
int config_get_delete_after_download(void);

// Web server getters
int config_get_webserver_port(void);
int config_get_cors_enabled(void);

// Path getters
const char* config_get_storage_path(void);      // /tmp/photo-booth
const char* config_get_images_path(void);       // /tmp/photo-booth/images
const char* config_get_metadata_path(void);     // /tmp/photo-booth/metadata
const char* config_get_qr_path(void);           // /tmp/photo-booth/qr
const char* config_get_web_path(void);          // /usr/local/packages/photo_booth/web

#endif
```

### Task 2.3: config.c

**File**: `app/config.c`

```c
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <syslog.h>

typedef struct {
    int gesture_enabled;
    float gesture_threshold;
    int debounce_ms;
    int detection_interval_us;
    
    int people_detection_enabled;
    int auto_crop_enabled;
    int min_crop_width;
    int min_crop_height;
    int crop_padding_percent;
    int max_people_count;
    
    int max_storage_mb;
    int expiry_minutes;
    int cleanup_interval_sec;
    int delete_after_download;
    
    int webserver_port;
    int cors_enabled;
    
    char storage_path[256];
    char images_path[256];
    char metadata_path[256];
    char qr_path[256];
    char web_path[256];
} Config;

static Config g_config;
static pthread_mutex_t g_config_mutex = PTHREAD_MUTEX_INITIALIZER;

void config_load_defaults(void) {
    pthread_mutex_lock(&g_config_mutex);
    
    g_config.gesture_enabled = 1;
    g_config.gesture_threshold = 0.75f;
    g_config.debounce_ms = 5000;
    g_config.detection_interval_us = 100000;  // 100ms = 10 FPS
    
    g_config.people_detection_enabled = 1;
    g_config.auto_crop_enabled = 1;
    g_config.min_crop_width = 1280;
    g_config.min_crop_height = 720;
    g_config.crop_padding_percent = 10;
    g_config.max_people_count = 10;
    
    g_config.max_storage_mb = 100;
    g_config.expiry_minutes = 10;
    g_config.cleanup_interval_sec = 60;
    g_config.delete_after_download = 0;
    
    g_config.webserver_port = 8080;
    g_config.cors_enabled = 1;
    
    strcpy(g_config.storage_path, "/tmp/photo-booth");
    snprintf(g_config.images_path, 256, "%s/images", g_config.storage_path);
    snprintf(g_config.metadata_path, 256, "%s/metadata", g_config.storage_path);
    snprintf(g_config.qr_path, 256, "%s/qr", g_config.storage_path);
    strcpy(g_config.web_path, "/usr/local/packages/photo_booth/web");
    
    pthread_mutex_unlock(&g_config_mutex);
    syslog(LOG_INFO, "Loaded default configuration");
}

int config_load(const char* filepath) {
    config_load_defaults();
    
    FILE* f = fopen(filepath, "r");
    if (!f) {
        syslog(LOG_WARNING, "Config file not found: %s", filepath);
        return -1;
    }
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char* json = malloc(size + 1);
    fread(json, 1, size, f);
    json[size] = '\0';
    fclose(f);
    
    pthread_mutex_lock(&g_config_mutex);
    
    // Simple JSON parsing (production should use proper JSON library)
    char* ptr;
    if ((ptr = strstr(json, "\"confidence_threshold\"")) != NULL)
        sscanf(ptr, "\"confidence_threshold\": %f", &g_config.gesture_threshold);
    if ((ptr = strstr(json, "\"debounce_seconds\"")) != NULL) {
        int sec; sscanf(ptr, "\"debounce_seconds\": %d", &sec);
        g_config.debounce_ms = sec * 1000;
    }
    if ((ptr = strstr(json, "\"expiry_minutes\"")) != NULL)
        sscanf(ptr, "\"expiry_minutes\": %d", &g_config.expiry_minutes);
    if ((ptr = strstr(json, "\"max_storage_mb\"")) != NULL)
        sscanf(ptr, "\"max_storage_mb\": %d", &g_config.max_storage_mb);
    if ((ptr = strstr(json, "\"port\"")) != NULL)
        sscanf(ptr, "\"port\": %d", &g_config.webserver_port);
    
    pthread_mutex_unlock(&g_config_mutex);
    free(json);
    
    syslog(LOG_INFO, "Loaded config from: %s", filepath);
    return 0;
}

void config_cleanup(void) { /* No cleanup needed */ }

// Getter implementations
int config_get_gesture_enabled(void) { return g_config.gesture_enabled; }
void config_set_gesture_enabled(int e) { 
    pthread_mutex_lock(&g_config_mutex);
    g_config.gesture_enabled = e;
    pthread_mutex_unlock(&g_config_mutex);
}
float config_get_gesture_threshold(void) { return g_config.gesture_threshold; }
int config_get_debounce_ms(void) { return g_config.debounce_ms; }
int config_get_detection_interval_us(void) { return g_config.detection_interval_us; }

int config_get_people_detection_enabled(void) { return g_config.people_detection_enabled; }
void config_set_people_detection_enabled(int e) {
    pthread_mutex_lock(&g_config_mutex);
    g_config.people_detection_enabled = e;
    pthread_mutex_unlock(&g_config_mutex);
}
int config_get_auto_crop_enabled(void) { return g_config.auto_crop_enabled; }
int config_get_min_crop_width(void) { return g_config.min_crop_width; }
int config_get_min_crop_height(void) { return g_config.min_crop_height; }
int config_get_crop_padding_percent(void) { return g_config.crop_padding_percent; }
int config_get_max_people_count(void) { return g_config.max_people_count; }

int config_get_max_storage_mb(void) { return g_config.max_storage_mb; }
int config_get_expiry_minutes(void) { return g_config.expiry_minutes; }
int config_get_cleanup_interval_sec(void) { return g_config.cleanup_interval_sec; }
int config_get_delete_after_download(void) { return g_config.delete_after_download; }

int config_get_webserver_port(void) { return g_config.webserver_port; }
int config_get_cors_enabled(void) { return g_config.cors_enabled; }

const char* config_get_storage_path(void) { return g_config.storage_path; }
const char* config_get_images_path(void) { return g_config.images_path; }
const char* config_get_metadata_path(void) { return g_config.metadata_path; }
const char* config_get_qr_path(void) { return g_config.qr_path; }
const char* config_get_web_path(void) { return g_config.web_path; }
```

---

## Phase 3: Utility Functions

### Task 3.1: utils.h

**File**: `app/utils.h`

```c
#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

// Generate UUID v4 string (36 chars + null terminator)
void utils_generate_uuid(char* buffer);

// Get camera's IP address
int utils_get_camera_ip(char* buffer, size_t size);

// Time since last capture in milliseconds
long utils_time_since_last_capture_ms(void);

// Record capture timestamp for debounce
void utils_record_capture_time(void);

#endif
```

### Task 3.2: utils.c

**File**: `app/utils.c`

```c
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <limits.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

static struct timeval g_last_capture = {0, 0};
static pthread_mutex_t g_time_mutex = PTHREAD_MUTEX_INITIALIZER;

void utils_generate_uuid(char* buffer) {
    unsigned char bytes[16];
    
    FILE* f = fopen("/dev/urandom", "rb");
    if (f) {
        fread(bytes, 1, 16, f);
        fclose(f);
    } else {
        srand(time(NULL));
        for (int i = 0; i < 16; i++) bytes[i] = rand() % 256;
    }
    
    bytes[6] = (bytes[6] & 0x0F) | 0x40;  // Version 4
    bytes[8] = (bytes[8] & 0x3F) | 0x80;  // Variant 1
    
    snprintf(buffer, 37,
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        bytes[0], bytes[1], bytes[2], bytes[3],
        bytes[4], bytes[5], bytes[6], bytes[7],
        bytes[8], bytes[9], bytes[10], bytes[11],
        bytes[12], bytes[13], bytes[14], bytes[15]);
}

int utils_get_camera_ip(char* buffer, size_t size) {
    struct ifaddrs *ifaddr, *ifa;
    
    if (getifaddrs(&ifaddr) == -1) {
        strncpy(buffer, "localhost", size);
        return -1;
    }
    
    for (ifa = ifaddr; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
        if (strcmp(ifa->ifa_name, "lo") == 0) continue;
        
        struct sockaddr_in* addr = (struct sockaddr_in*)ifa->ifa_addr;
        inet_ntop(AF_INET, &addr->sin_addr, buffer, size);
        freeifaddrs(ifaddr);
        return 0;
    }
    
    freeifaddrs(ifaddr);
    strncpy(buffer, "localhost", size);
    return -1;
}

long utils_time_since_last_capture_ms(void) {
    pthread_mutex_lock(&g_time_mutex);
    
    if (g_last_capture.tv_sec == 0) {
        pthread_mutex_unlock(&g_time_mutex);
        return LONG_MAX;
    }
    
    struct timeval now;
    gettimeofday(&now, NULL);
    
    long diff = (now.tv_sec - g_last_capture.tv_sec) * 1000 +
                (now.tv_usec - g_last_capture.tv_usec) / 1000;
    
    pthread_mutex_unlock(&g_time_mutex);
    return diff;
}

void utils_record_capture_time(void) {
    pthread_mutex_lock(&g_time_mutex);
    gettimeofday(&g_last_capture, NULL);
    pthread_mutex_unlock(&g_time_mutex);
}
```

---

## Phase 4: Storage Management

### Task 4.1: storage_manager.h

**File**: `app/storage_manager.h`

```c
#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include <time.h>

typedef struct {
    char uuid[64];
    time_t timestamp;
    time_t expiry;
    int people_count;
    int download_count;
    int was_cropped;
    char image_path[256];
} ImageMetadata;

// Initialize storage directories
int storage_manager_init(void);

// Cleanup
void storage_manager_cleanup(void);

// Save metadata for captured image
int storage_manager_save_metadata(const ImageMetadata* meta);

// Get metadata by UUID (returns 0 on success, -1 if not found/expired)
int storage_manager_get_metadata(const char* uuid, ImageMetadata* meta);

// Increment download counter
void storage_manager_increment_download(const char* uuid);

// Run cleanup cycle (delete expired, enforce limits)
void storage_manager_run_cleanup(void);

// Statistics
int storage_manager_get_image_count(void);
float storage_manager_get_used_mb(void);

#endif
```

### Task 4.2: storage_manager.c

**File**: `app/storage_manager.c`

```c
#include "storage_manager.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <syslog.h>
#include <errno.h>

static int ensure_dir(const char* path) {
    struct stat st;
    if (stat(path, &st) == 0) return S_ISDIR(st.st_mode) ? 0 : -1;
    if (mkdir(path, 0755) != 0) {
        syslog(LOG_ERR, "mkdir failed: %s: %s", path, strerror(errno));
        return -1;
    }
    return 0;
}

int storage_manager_init(void) {
    if (ensure_dir(config_get_storage_path()) != 0) return -1;
    if (ensure_dir(config_get_images_path()) != 0) return -1;
    if (ensure_dir(config_get_metadata_path()) != 0) return -1;
    if (ensure_dir(config_get_qr_path()) != 0) return -1;
    syslog(LOG_INFO, "Storage initialized: %s", config_get_storage_path());
    return 0;
}

void storage_manager_cleanup(void) { }

int storage_manager_save_metadata(const ImageMetadata* meta) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.json", config_get_metadata_path(), meta->uuid);
    
    FILE* f = fopen(path, "w");
    if (!f) {
        syslog(LOG_ERR, "Cannot create: %s", path);
        return -1;
    }
    
    fprintf(f, "{\n"
        "  \"uuid\": \"%s\",\n"
        "  \"timestamp\": %ld,\n"
        "  \"expiry\": %ld,\n"
        "  \"people_count\": %d,\n"
        "  \"download_count\": %d,\n"
        "  \"was_cropped\": %s,\n"
        "  \"image_path\": \"%s\"\n"
        "}\n",
        meta->uuid, meta->timestamp, meta->expiry,
        meta->people_count, meta->download_count,
        meta->was_cropped ? "true" : "false",
        meta->image_path);
    
    fclose(f);
    return 0;
}

int storage_manager_get_metadata(const char* uuid, ImageMetadata* meta) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.json", config_get_metadata_path(), uuid);
    
    FILE* f = fopen(path, "r");
    if (!f) return -1;
    
    memset(meta, 0, sizeof(ImageMetadata));
    strncpy(meta->uuid, uuid, sizeof(meta->uuid) - 1);
    
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "\"timestamp\":"))
            sscanf(line, " \"timestamp\": %ld", &meta->timestamp);
        else if (strstr(line, "\"expiry\":"))
            sscanf(line, " \"expiry\": %ld", &meta->expiry);
        else if (strstr(line, "\"people_count\":"))
            sscanf(line, " \"people_count\": %d", &meta->people_count);
        else if (strstr(line, "\"download_count\":"))
            sscanf(line, " \"download_count\": %d", &meta->download_count);
        else if (strstr(line, "\"was_cropped\":"))
            meta->was_cropped = strstr(line, "true") != NULL;
        else if (strstr(line, "\"image_path\":")) {
            char* s = strchr(line, ':'); if (!s) continue;
            s = strchr(s, '"'); if (!s) continue; s++;
            char* e = strchr(s, '"'); if (!e) continue;
            size_t len = e - s;
            if (len < sizeof(meta->image_path))
                strncpy(meta->image_path, s, len);
        }
    }
    fclose(f);
    
    // Check expiry
    if (meta->expiry > 0 && time(NULL) > meta->expiry) return -1;
    return 0;
}

void storage_manager_increment_download(const char* uuid) {
    ImageMetadata meta;
    if (storage_manager_get_metadata(uuid, &meta) != 0) return;
    meta.download_count++;
    storage_manager_save_metadata(&meta);
    
    if (config_get_delete_after_download() && meta.download_count >= 1) {
        unlink(meta.image_path);
        char qr[512], js[512];
        snprintf(qr, sizeof(qr), "%s/%s.png", config_get_qr_path(), uuid);
        snprintf(js, sizeof(js), "%s/%s.json", config_get_metadata_path(), uuid);
        unlink(qr);
        unlink(js);
        syslog(LOG_INFO, "Deleted after download: %s", uuid);
    }
}

void storage_manager_run_cleanup(void) {
    time_t now = time(NULL);
    int deleted = 0;
    
    DIR* dir = opendir(config_get_metadata_path());
    if (!dir) return;
    
    struct dirent* entry;
    while ((entry = readdir(dir))) {
        if (entry->d_type != DT_REG) continue;
        if (!strstr(entry->d_name, ".json")) continue;
        
        char uuid[64];
        strncpy(uuid, entry->d_name, sizeof(uuid) - 1);
        char* dot = strrchr(uuid, '.');
        if (dot) *dot = '\0';
        
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", config_get_metadata_path(), entry->d_name);
        
        FILE* f = fopen(path, "r");
        if (!f) continue;
        
        time_t expiry = 0;
        char image_path[256] = {0};
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "\"expiry\":"))
                sscanf(line, " \"expiry\": %ld", &expiry);
            else if (strstr(line, "\"image_path\":")) {
                char* s = strchr(line, ':'); if (!s) continue;
                s = strchr(s, '"'); if (!s) continue; s++;
                char* e = strchr(s, '"'); if (!e) continue;
                strncpy(image_path, s, e - s);
            }
        }
        fclose(f);
        
        if (expiry > 0 && now > expiry) {
            if (image_path[0]) unlink(image_path);
            char qr[512];
            snprintf(qr, sizeof(qr), "%s/%s.png", config_get_qr_path(), uuid);
            unlink(qr);
            unlink(path);
            deleted++;
        }
    }
    closedir(dir);
    
    if (deleted > 0)
        syslog(LOG_INFO, "Cleanup: deleted %d expired images", deleted);
}

int storage_manager_get_image_count(void) {
    int count = 0;
    DIR* dir = opendir(config_get_images_path());
    if (!dir) return 0;
    
    struct dirent* e;
    while ((e = readdir(dir)))
        if (e->d_type == DT_REG && strstr(e->d_name, ".jpg")) count++;
    closedir(dir);
    return count;
}

float storage_manager_get_used_mb(void) {
    long bytes = 0;
    DIR* dir = opendir(config_get_images_path());
    if (!dir) return 0.0f;
    
    struct dirent* e;
    while ((e = readdir(dir))) {
        if (e->d_type != DT_REG) continue;
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", config_get_images_path(), e->d_name);
        struct stat st;
        if (stat(path, &st) == 0) bytes += st.st_size;
    }
    closedir(dir);
    return bytes / (1024.0f * 1024.0f);
}
```

---

*Continue to Part 2 for Phases 5-9...*
