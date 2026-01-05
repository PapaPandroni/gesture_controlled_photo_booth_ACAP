# ACAP Photo Booth - Specification Part 2 (Phases 5-9)

*Continuation from Part 1*

---

## Phase 5: Image Capture (VDO API)

### Task 5.1: image_handler.h

**File**: `app/image_handler.h`

```c
#ifndef IMAGE_HANDLER_H
#define IMAGE_HANDLER_H

typedef struct {
    int success;
    char filepath[256];
    int width;
    int height;
    long timestamp;
} CaptureResult;

int image_handler_init(void);
void image_handler_cleanup(void);
CaptureResult image_handler_capture(void);

#endif
```

### Task 5.2: image_handler.c

**File**: `app/image_handler.c`

```c
#include "image_handler.h"
#include "config.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <syslog.h>
#include <vdo-stream.h>
#include <vdo-frame.h>

static VdoStream* g_stream = NULL;

int image_handler_init(void) {
    GError* error = NULL;
    
    VdoMap* settings = vdo_map_new();
    vdo_map_set_uint32(settings, "format", VDO_FORMAT_JPEG);
    vdo_map_set_uint32(settings, "width", 1920);
    vdo_map_set_uint32(settings, "height", 1080);
    vdo_map_set_uint32(settings, "framerate", 1);
    
    g_stream = vdo_stream_new(settings, NULL, &error);
    g_object_unref(settings);
    
    if (!g_stream) {
        syslog(LOG_ERR, "VDO create failed: %s", error ? error->message : "unknown");
        if (error) g_error_free(error);
        return -1;
    }
    
    if (!vdo_stream_start(g_stream, &error)) {
        syslog(LOG_ERR, "VDO start failed: %s", error ? error->message : "unknown");
        if (error) g_error_free(error);
        g_object_unref(g_stream);
        g_stream = NULL;
        return -1;
    }
    
    syslog(LOG_INFO, "VDO initialized (1920x1080 JPEG)");
    return 0;
}

void image_handler_cleanup(void) {
    if (g_stream) {
        vdo_stream_stop(g_stream);
        g_object_unref(g_stream);
        g_stream = NULL;
    }
}

CaptureResult image_handler_capture(void) {
    CaptureResult result = {0};
    GError* error = NULL;
    
    if (!g_stream) {
        syslog(LOG_ERR, "VDO not initialized");
        return result;
    }
    
    VdoFrame* frame = vdo_stream_get_frame(g_stream, &error);
    if (!frame) {
        syslog(LOG_ERR, "Get frame failed: %s", error ? error->message : "unknown");
        if (error) g_error_free(error);
        return result;
    }
    
    gsize data_size;
    gpointer data = vdo_frame_get_data(frame, &data_size);
    
    if (!data || data_size == 0) {
        syslog(LOG_ERR, "Empty frame");
        g_object_unref(frame);
        return result;
    }
    
    time_t now = time(NULL);
    char uuid[37];
    utils_generate_uuid(uuid);
    
    snprintf(result.filepath, sizeof(result.filepath),
             "%s/%ld_%s.jpg", config_get_images_path(), now, uuid);
    
    FILE* f = fopen(result.filepath, "wb");
    if (!f) {
        syslog(LOG_ERR, "Cannot create: %s", result.filepath);
        g_object_unref(frame);
        return result;
    }
    
    if (fwrite(data, 1, data_size, f) == data_size) {
        result.success = 1;
        result.width = vdo_frame_get_width(frame);
        result.height = vdo_frame_get_height(frame);
        result.timestamp = now;
        syslog(LOG_INFO, "Captured: %s (%dx%d)", 
               result.filepath, result.width, result.height);
    }
    
    fclose(f);
    g_object_unref(frame);
    return result;
}
```

---

## Phase 6: QR Code Generation

### Task 6.1: qr_generator.h

**File**: `app/qr_generator.h`

```c
#ifndef QR_GENERATOR_H
#define QR_GENERATOR_H

int qr_generator_init(void);
int qr_generator_create(const char* url, const char* uuid);

#endif
```

### Task 6.2: qr_generator.c

**File**: `app/qr_generator.c`

```c
#include "qr_generator.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <syslog.h>
#include <qrencode.h>
#include <png.h>

#define QR_SIZE 300
#define QR_MARGIN 4

int qr_generator_init(void) {
    syslog(LOG_INFO, "QR generator ready");
    return 0;
}

static int write_png(QRcode* qr, const char* path) {
    int realwidth = qr->width + QR_MARGIN * 2;
    int scale = QR_SIZE / realwidth;
    if (scale < 1) scale = 1;
    int imgwidth = realwidth * scale;
    
    FILE* f = fopen(path, "wb");
    if (!f) return -1;
    
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    png_infop info = png_create_info_struct(png);
    
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        fclose(f);
        return -1;
    }
    
    png_init_io(png, f);
    png_set_IHDR(png, info, imgwidth, imgwidth, 8, PNG_COLOR_TYPE_GRAY,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);
    
    unsigned char* row = malloc(imgwidth);
    
    for (int y = 0; y < imgwidth; y++) {
        int qr_y = y / scale - QR_MARGIN;
        for (int x = 0; x < imgwidth; x++) {
            int qr_x = x / scale - QR_MARGIN;
            if (qr_x < 0 || qr_x >= qr->width || qr_y < 0 || qr_y >= qr->width)
                row[x] = 255;
            else
                row[x] = (qr->data[qr_y * qr->width + qr_x] & 1) ? 0 : 255;
        }
        png_write_row(png, row);
    }
    
    png_write_end(png, info);
    free(row);
    png_destroy_write_struct(&png, &info);
    fclose(f);
    return 0;
}

int qr_generator_create(const char* url, const char* uuid) {
    QRcode* qr = QRcode_encodeString(url, 0, QR_ECLEVEL_M, QR_MODE_8, 1);
    if (!qr) {
        syslog(LOG_ERR, "QR encode failed");
        return -1;
    }
    
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.png", config_get_qr_path(), uuid);
    
    int ret = write_png(qr, path);
    QRcode_free(qr);
    
    if (ret == 0) syslog(LOG_INFO, "QR created: %s", path);
    return ret;
}
```

---

## Phase 7: Web Server

### Task 7.1: webserver.h

**File**: `app/webserver.h`

```c
#ifndef WEBSERVER_H
#define WEBSERVER_H

int webserver_start(int port);
void webserver_stop(void);
void webserver_set_current_image(const char* uuid);
const char* webserver_get_current_image(void);

#endif
```

### Task 7.2: webserver.c

**File**: `app/webserver.c`

```c
#include "webserver.h"
#include "config.h"
#include "storage_manager.h"
#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <syslog.h>
#include <sys/stat.h>

static struct MHD_Daemon* g_daemon = NULL;
static char g_current_uuid[64] = {0};
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

extern void trigger_capture_sequence(void);

static int send_str(struct MHD_Connection* c, const char* s, const char* t, int code) {
    struct MHD_Response* r = MHD_create_response_from_buffer(strlen(s), (void*)s, MHD_RESPMEM_MUST_COPY);
    MHD_add_response_header(r, "Content-Type", t);
    if (config_get_cors_enabled()) MHD_add_response_header(r, "Access-Control-Allow-Origin", "*");
    int ret = MHD_queue_response(c, code, r);
    MHD_destroy_response(r);
    return ret;
}

static int send_file(struct MHD_Connection* c, const char* path, const char* type) {
    FILE* f = fopen(path, "rb");
    if (!f) return send_str(c, "Not found", "text/plain", 404);
    
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char* buf = malloc(sz); fread(buf, 1, sz, f); fclose(f);
    
    struct MHD_Response* r = MHD_create_response_from_buffer(sz, buf, MHD_RESPMEM_MUST_FREE);
    MHD_add_response_header(r, "Content-Type", type);
    if (strstr(type, "jpeg")) MHD_add_response_header(r, "Content-Disposition", "attachment; filename=\"photo.jpg\"");
    int ret = MHD_queue_response(c, 200, r);
    MHD_destroy_response(r);
    return ret;
}

static char* load_template(const char* name, const char* uuid) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", config_get_web_path(), name);
    
    FILE* f = fopen(path, "r");
    if (!f) return NULL;
    
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char* tpl = malloc(sz + 1); fread(tpl, 1, sz, f); tpl[sz] = '\0'; fclose(f);
    
    if (!uuid) return tpl;
    
    ImageMetadata m; int has = (storage_manager_get_metadata(uuid, &m) == 0);
    char* res = malloc(sz * 2); char* src = tpl; char* dst = res;
    
    while (*src) {
        if (strncmp(src, "{{UUID}}", 8) == 0) { strcpy(dst, uuid); dst += strlen(uuid); src += 8; }
        else if (strncmp(src, "{{PEOPLE_COUNT}}", 16) == 0) { dst += sprintf(dst, "%d", has ? m.people_count : 0); src += 16; }
        else if (strncmp(src, "{{EXPIRY_SECONDS}}", 18) == 0) { 
            int r = has ? (int)(m.expiry - time(NULL)) : config_get_expiry_minutes() * 60;
            dst += sprintf(dst, "%d", r > 0 ? r : 0); src += 18; 
        }
        else *dst++ = *src++;
    }
    *dst = '\0'; free(tpl);
    return res;
}

static enum MHD_Result handler(void* cls, struct MHD_Connection* c, const char* url,
    const char* method, const char* ver, const char* up, size_t* ups, void** cc) {
    (void)cls; (void)ver; (void)up; (void)ups; (void)cc;
    
    if (strcmp(method, "GET") != 0) return send_str(c, "Method not allowed", "text/plain", 405);
    
    if (strcmp(url, "/") == 0) {
        pthread_mutex_lock(&g_mutex);
        if (g_current_uuid[0]) {
            char loc[128]; snprintf(loc, sizeof(loc), "/download/%s", g_current_uuid);
            pthread_mutex_unlock(&g_mutex);
            struct MHD_Response* r = MHD_create_response_from_buffer(0, NULL, MHD_RESPMEM_PERSISTENT);
            MHD_add_response_header(r, "Location", loc);
            int ret = MHD_queue_response(c, 302, r); MHD_destroy_response(r);
            return ret;
        }
        pthread_mutex_unlock(&g_mutex);
        char* h = load_template("index.html", NULL);
        if (h) { int r = send_str(c, h, "text/html", 200); free(h); return r; }
        return send_str(c, "<h1>Photo Booth Ready</h1>", "text/html", 200);
    }
    
    if (strncmp(url, "/download/", 10) == 0) {
        const char* uuid = url + 10;
        ImageMetadata m;
        if (storage_manager_get_metadata(uuid, &m) != 0) return send_str(c, "Not found", "text/plain", 404);
        char* h = load_template("download.html", uuid);
        if (h) { int r = send_str(c, h, "text/html", 200); free(h); return r; }
        return send_str(c, "Error", "text/plain", 500);
    }
    
    if (strncmp(url, "/image/", 7) == 0) {
        ImageMetadata m;
        if (storage_manager_get_metadata(url + 7, &m) != 0) return send_str(c, "Not found", "text/plain", 404);
        storage_manager_increment_download(url + 7);
        return send_file(c, m.image_path, "image/jpeg");
    }
    
    if (strncmp(url, "/qr/", 4) == 0) {
        char p[512]; snprintf(p, sizeof(p), "%s/%s", config_get_qr_path(), url + 4);
        return send_file(c, p, "image/png");
    }
    
    if (strcmp(url, "/status") == 0) {
        char j[512];
        pthread_mutex_lock(&g_mutex);
        snprintf(j, sizeof(j), "{\"status\":\"running\",\"current_image\":%s%s%s,\"image_count\":%d,\"storage_used_mb\":%.1f}",
            g_current_uuid[0] ? "\"" : "null", g_current_uuid[0] ? g_current_uuid : "", g_current_uuid[0] ? "\"" : "",
            storage_manager_get_image_count(), storage_manager_get_used_mb());
        pthread_mutex_unlock(&g_mutex);
        return send_str(c, j, "application/json", 200);
    }
    
    if (strcmp(url, "/api/capture") == 0) {
        trigger_capture_sequence();
        pthread_mutex_lock(&g_mutex);
        char j[128]; snprintf(j, sizeof(j), "{\"success\":true,\"uuid\":\"%s\"}", g_current_uuid);
        pthread_mutex_unlock(&g_mutex);
        return send_str(c, j, "application/json", 200);
    }
    
    // Static files
    if (strstr(url, "..")) return send_str(c, "Forbidden", "text/plain", 403);
    char p[512]; snprintf(p, sizeof(p), "%s%s", config_get_web_path(), url);
    struct stat st;
    if (stat(p, &st) == 0 && S_ISREG(st.st_mode)) {
        const char* t = "text/plain";
        if (strstr(url, ".html")) t = "text/html";
        else if (strstr(url, ".css")) t = "text/css";
        else if (strstr(url, ".js")) t = "application/javascript";
        return send_file(c, p, t);
    }
    
    return send_str(c, "Not found", "text/plain", 404);
}

int webserver_start(int port) {
    g_daemon = MHD_start_daemon(MHD_USE_THREAD_PER_CONNECTION, port, NULL, NULL, &handler, NULL, MHD_OPTION_END);
    if (!g_daemon) { syslog(LOG_ERR, "HTTP failed port %d", port); return -1; }
    syslog(LOG_INFO, "HTTP started port %d", port);
    return 0;
}

void webserver_stop(void) { if (g_daemon) { MHD_stop_daemon(g_daemon); g_daemon = NULL; } }

void webserver_set_current_image(const char* uuid) {
    pthread_mutex_lock(&g_mutex);
    strncpy(g_current_uuid, uuid, sizeof(g_current_uuid) - 1);
    pthread_mutex_unlock(&g_mutex);
}

const char* webserver_get_current_image(void) { return g_current_uuid[0] ? g_current_uuid : NULL; }
```

---

## Phase 8: ML Detection (Stubs)

### Task 8.1: gesture_detector.h / gesture_detector.c

**File**: `app/gesture_detector.h`

```c
#ifndef GESTURE_DETECTOR_H
#define GESTURE_DETECTOR_H

typedef struct { int detected; float confidence; int x, y; } GestureResult;

int gesture_detector_init(void);
void gesture_detector_cleanup(void);
int gesture_detector_is_enabled(void);
GestureResult gesture_detector_process_frame(void);

#endif
```

**File**: `app/gesture_detector.c`

```c
#include "gesture_detector.h"
#include "config.h"
#include <syslog.h>

static int g_init = 0;

int gesture_detector_init(void) {
#ifdef USE_TFLITE
    // Load model from /usr/local/packages/photo_booth/models/hand_gesture.tflite
    // Initialize TFLite interpreter
    // See TensorFlow Lite C API documentation
    syslog(LOG_INFO, "Gesture detector: TFLite init");
    g_init = 1;
    return 0;
#else
    syslog(LOG_WARNING, "Gesture detector: TFLite not compiled");
    return -1;
#endif
}

void gesture_detector_cleanup(void) { g_init = 0; }
int gesture_detector_is_enabled(void) { return g_init && config_get_gesture_enabled(); }

GestureResult gesture_detector_process_frame(void) {
    GestureResult r = {0};
    // TODO: Get frame, preprocess, run inference, parse output
    return r;
}
```

### Task 8.2: people_counter.h / people_counter.c

**File**: `app/people_counter.h`

```c
#ifndef PEOPLE_COUNTER_H
#define PEOPLE_COUNTER_H

typedef struct { int people_count; int was_cropped; char output_path[256]; } CropResult;

int people_counter_init(void);
void people_counter_cleanup(void);
CropResult people_counter_detect_and_crop(const char* input_path);

#endif
```

**File**: `app/people_counter.c`

```c
#include "people_counter.h"
#include "config.h"
#include <string.h>
#include <syslog.h>

static int g_init = 0;

int people_counter_init(void) {
#ifdef USE_TFLITE
    syslog(LOG_INFO, "People counter: TFLite init");
    g_init = 1;
    return 0;
#else
    syslog(LOG_WARNING, "People counter: TFLite not compiled");
    return -1;
#endif
}

void people_counter_cleanup(void) { g_init = 0; }

CropResult people_counter_detect_and_crop(const char* input_path) {
    CropResult r = {0};
    strncpy(r.output_path, input_path, sizeof(r.output_path) - 1);
    // TODO: Load image, detect people, calculate crop, apply crop
    return r;
}
```

---

## Phase 9: Main Application

### Task 9.1: main.c

**File**: `app/main.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <syslog.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "utils.h"
#include "storage_manager.h"
#include "image_handler.h"
#include "gesture_detector.h"
#include "people_counter.h"
#include "qr_generator.h"
#include "webserver.h"

static volatile int g_running = 1;
static pthread_t g_gesture_thread, g_cleanup_thread;

static void sig_handler(int s) { if (s == SIGTERM || s == SIGINT) g_running = 0; }

void trigger_capture_sequence(void) {
    syslog(LOG_INFO, "=== CAPTURE START ===");
    
    CaptureResult cap = image_handler_capture();
    if (!cap.success) { syslog(LOG_ERR, "Capture failed"); return; }
    
    CropResult crop = people_counter_detect_and_crop(cap.filepath);
    
    char uuid[37];
    utils_generate_uuid(uuid);
    
    ImageMetadata meta = {0};
    strncpy(meta.uuid, uuid, sizeof(meta.uuid) - 1);
    meta.timestamp = time(NULL);
    meta.expiry = meta.timestamp + config_get_expiry_minutes() * 60;
    meta.people_count = crop.people_count;
    meta.was_cropped = crop.was_cropped;
    strncpy(meta.image_path, crop.output_path, sizeof(meta.image_path) - 1);
    storage_manager_save_metadata(&meta);
    
    char ip[64], url[256];
    utils_get_camera_ip(ip, sizeof(ip));
    snprintf(url, sizeof(url), "http://%s:%d/download/%s", ip, config_get_webserver_port(), uuid);
    qr_generator_create(url, uuid);
    
    webserver_set_current_image(uuid);
    utils_record_capture_time();
    
    syslog(LOG_INFO, "=== CAPTURE DONE: %s ===", uuid);
}

static void* gesture_loop(void* arg) {
    (void)arg;
    while (g_running) {
        if (gesture_detector_is_enabled()) {
            GestureResult r = gesture_detector_process_frame();
            if (r.detected && r.confidence > config_get_gesture_threshold()) {
                if (utils_time_since_last_capture_ms() > config_get_debounce_ms()) {
                    syslog(LOG_INFO, "Gesture! conf=%.2f", r.confidence);
                    trigger_capture_sequence();
                }
            }
        }
        usleep(config_get_detection_interval_us());
    }
    return NULL;
}

static void* cleanup_loop(void* arg) {
    (void)arg;
    while (g_running) {
        storage_manager_run_cleanup();
        for (int i = 0; i < config_get_cleanup_interval_sec() && g_running; i++) sleep(1);
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    
    openlog("photo_booth", LOG_PID | LOG_CONS, LOG_USER);
    syslog(LOG_INFO, "Starting...");
    
    signal(SIGTERM, sig_handler);
    signal(SIGINT, sig_handler);
    
    if (config_load("/usr/local/packages/photo_booth/config.json") != 0)
        config_load_defaults();
    
    if (storage_manager_init() != 0) return 1;
    if (image_handler_init() != 0) return 1;
    
    if (config_get_gesture_enabled() && gesture_detector_init() != 0)
        config_set_gesture_enabled(0);
    if (config_get_people_detection_enabled() && people_counter_init() != 0)
        config_set_people_detection_enabled(0);
    
    qr_generator_init();
    if (webserver_start(config_get_webserver_port()) != 0) return 1;
    
    if (config_get_gesture_enabled())
        pthread_create(&g_gesture_thread, NULL, gesture_loop, NULL);
    pthread_create(&g_cleanup_thread, NULL, cleanup_loop, NULL);
    
    syslog(LOG_INFO, "Ready on port %d", config_get_webserver_port());
    
    while (g_running) sleep(1);
    
    if (config_get_gesture_enabled()) pthread_join(g_gesture_thread, NULL);
    pthread_join(g_cleanup_thread, NULL);
    
    webserver_stop();
    gesture_detector_cleanup();
    people_counter_cleanup();
    image_handler_cleanup();
    
    syslog(LOG_INFO, "Stopped");
    closelog();
    return 0;
}
```

---

## HTML Templates

### web/index.html

```html
<!DOCTYPE html>
<html><head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Photo Booth</title>
    <link rel="stylesheet" href="/style.css">
</head><body>
    <div class="container">
        <h1>📸 Photo Booth</h1>
        <div class="status-card">
            <div class="pulse"></div>
            <p>Waiting for gesture...</p>
            <p class="hint">Raise your open palm</p>
        </div>
        <div id="stats">Loading...</div>
    </div>
    <script>
        setInterval(() => fetch('/status').then(r=>r.json()).then(d=>{
            document.getElementById('stats').textContent = 
                'Photos: ' + d.image_count + ' | ' + d.storage_used_mb.toFixed(1) + ' MB';
            if (d.current_image) location.href = '/download/' + d.current_image;
        }).catch(()=>{}), 2000);
    </script>
</body></html>
```

### web/download.html

```html
<!DOCTYPE html>
<html><head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Photo Ready!</title>
    <link rel="stylesheet" href="/style.css">
</head><body>
    <div class="container">
        <h1>📸 Your Photo!</h1>
        <img src="/qr/{{UUID}}.png" class="qr">
        <p class="timer">Expires: <span id="t">--:--</span></p>
        <a href="/image/{{UUID}}" class="btn" download="photo.jpg">Download</a>
        <p class="info">People: {{PEOPLE_COUNT}}</p>
    </div>
    <script>
        let s={{EXPIRY_SECONDS}}, e=document.getElementById('t');
        setInterval(()=>{
            if(s<=0){e.textContent='Expired';setTimeout(()=>location.href='/',2000);return;}
            e.textContent=Math.floor(s/60)+':'+String(s%60).padStart(2,'0');s--;
        },1000);
    </script>
</body></html>
```

### web/style.css

```css
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui;background:linear-gradient(135deg,#667eea,#764ba2);
min-height:100vh;display:flex;align-items:center;justify-content:center;padding:20px}
.container{background:#fff;border-radius:20px;padding:40px;max-width:450px;width:100%;text-align:center;box-shadow:0 20px 60px rgba(0,0,0,.3)}
h1{margin-bottom:30px}
.status-card{background:#f5f5f5;border-radius:12px;padding:30px;margin-bottom:20px}
.pulse{width:20px;height:20px;background:#ffc107;border-radius:50%;margin:0 auto 15px;animation:p 2s infinite}
@keyframes p{50%{opacity:.5;transform:scale(1.1)}}
.hint{color:#666;font-size:14px;margin-top:10px}
.qr{width:220px;height:220px;margin:20px auto;display:block;border:4px solid #eee;border-radius:12px}
.timer{font-size:22px;font-weight:bold;color:#e74c3c;margin:20px 0}
.btn{display:inline-block;padding:15px 40px;background:linear-gradient(135deg,#667eea,#764ba2);color:#fff;text-decoration:none;border-radius:30px;font-weight:600}
.info{color:#888;font-size:14px;margin-top:20px}
#stats{color:#999;font-size:12px}
```

---

## Build & Deploy

```bash
# Build
docker run --rm -v $(pwd):/opt/app axisecp/acap-native-sdk:1.15-armv7hf-ubuntu24.04 \
  bash -c "cd /opt/app && make clean && make && make package"

# Install
curl -u root:PASS -F "file=@photo_booth_1_0_0_armv7hf.eap" \
  http://CAMERA/axis-cgi/applications/upload.cgi

# Start
curl -u root:PASS "http://CAMERA/axis-cgi/applications/control.cgi?action=start&package=photo_booth"

# Logs
ssh root@CAMERA "logread -f | grep photo_booth"

# Test
curl http://CAMERA:8080/status
curl http://CAMERA:8080/api/capture
```

---

## API Reference

| Endpoint | Description |
|----------|-------------|
| GET `/` | Status page or redirect |
| GET `/status` | JSON status |
| GET `/download/:uuid` | Download page |
| GET `/image/:uuid` | JPEG file |
| GET `/qr/:uuid.png` | QR image |
| GET `/api/capture` | Manual trigger |

---

## Testing Checklist

- [ ] Compiles without errors
- [ ] Package installs on camera
- [ ] Web UI loads at :8080
- [ ] /api/capture works
- [ ] QR codes scan on mobile
- [ ] Images expire correctly
- [ ] Stable 24+ hours

---

*End of Specification*
