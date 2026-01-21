#include "gesture_detector.h"
#include "mqtt_client.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <jansson.h>

static GestureDetectorConfig g_config;
static GestureCallback g_callback = NULL;
static bool g_running = false;
static bool g_initialized = false;
static time_t g_last_trigger = 0;

// Parse DetectX MQTT message format:
// {"detections":[{"label":"thumbs_up","c":85,"x":274,"y":224,"w":180,"h":104}],...}
static void on_mqtt_message(const char *topic, const char *payload) {
    if (!g_running || !g_callback) return;

    // Check debounce
    time_t now = time(NULL);
    if ((now - g_last_trigger) * 1000 < g_config.debounce_ms) {
        return;
    }

    // Parse JSON
    json_error_t error;
    json_t *root = json_loads(payload, 0, &error);
    if (!root) {
        fprintf(stderr, "Gesture: JSON parse error: %s\n", error.text);
        return;
    }

    json_t *detections = json_object_get(root, "detections");
    if (!json_is_array(detections)) {
        json_decref(root);
        return;
    }

    size_t index;
    json_t *detection;
    json_array_foreach(detections, index, detection) {
        const char *label = json_string_value(json_object_get(detection, "label"));
        int confidence = json_integer_value(json_object_get(detection, "c"));

        if (!label || confidence < g_config.confidence_threshold) {
            continue;
        }

        GestureType gesture = GESTURE_NONE;
        // Support multiple label formats (HaGRID/HandGestures ACAP, custom models)
        if (strcmp(label, "thumbs_up") == 0 || strcmp(label, "like") == 0 ||
            strcmp(label, "Thumbs up") == 0 || strcmp(label, "Thumbs Up") == 0) {
            gesture = GESTURE_THUMBS_UP;
        } else if (strcmp(label, "peace") == 0 || strcmp(label, "Peace") == 0 ||
                   strcmp(label, "two") == 0) {
            gesture = GESTURE_PEACE;
        } else if (strcmp(label, "palm") == 0 || strcmp(label, "stop") == 0 ||
                   strcmp(label, "Stop") == 0 || strcmp(label, "Palm") == 0 ||
                   strcmp(label, "five") == 0) {
            gesture = GESTURE_PALM;
        }

        if (gesture != GESTURE_NONE) {
            fprintf(stderr, "Gesture: Detected %s (confidence: %d%%)\n", label, confidence);
            g_last_trigger = now;
            if (g_callback) {
                fprintf(stderr, "Gesture: Invoking callback\n");
                g_callback(gesture, confidence);
            } else {
                fprintf(stderr, "Gesture: Warning - no callback registered!\n");
            }
            break;  // Only trigger once per message
        }
    }

    json_decref(root);
}

static void on_mqtt_connection(int state) {
    fprintf(stderr, "Gesture: MQTT connection state: %d\n", state);
    fprintf(stderr, "Gesture: g_running=%d, topic='%s'\n", g_running, g_config.mqtt_topic);

    // Subscribe when connected (state 4 = MQTT_CONNECTED)
    if (state == 4 && g_running) {
        fprintf(stderr, "Gesture: Attempting to subscribe to %s\n", g_config.mqtt_topic);
        if (MQTT_Subscribe(g_config.mqtt_topic) == 0) {
            fprintf(stderr, "Gesture: Subscribed to %s\n", g_config.mqtt_topic);
        } else {
            fprintf(stderr, "Gesture: Failed to subscribe to %s\n", g_config.mqtt_topic);
        }
    } else {
        fprintf(stderr, "Gesture: Skipping subscription (state=%d, running=%d)\n", state, g_running);
    }
}

int gesture_detector_init(const GestureDetectorConfig *config) {
    if (g_initialized) {
        fprintf(stderr, "Gesture detector already initialized\n");
        return -1;
    }

    memcpy(&g_config, config, sizeof(GestureDetectorConfig));

    // Initialize MQTT client with broker configuration
    if (MQTT_Init(config->mqtt_broker, config->mqtt_port, on_mqtt_connection, on_mqtt_message) != 0) {
        fprintf(stderr, "Gesture: Failed to initialize MQTT\n");
        return -1;
    }

    g_initialized = true;
    fprintf(stderr, "Gesture detector initialized (threshold: %d%%)\n",
            config->confidence_threshold);
    return 0;
}

void gesture_detector_set_callback(GestureCallback callback) {
    g_callback = callback;
}

int gesture_detector_start(void) {
    fprintf(stderr, "Gesture: gesture_detector_start() called, g_initialized=%d, g_running=%d\n",
            g_initialized, g_running);
    if (!g_initialized) return -1;
    if (g_running) return 0;

    g_running = true;
    fprintf(stderr, "Gesture detector started, waiting for MQTT connection to subscribe to: %s\n", g_config.mqtt_topic);
    return 0;
}

void gesture_detector_stop(void) {
    if (!g_running) return;
    MQTT_Unsubscribe(g_config.mqtt_topic);
    g_running = false;
    fprintf(stderr, "Gesture detector stopped\n");
}

void gesture_detector_shutdown(void) {
    gesture_detector_stop();
    MQTT_Cleanup();
    g_initialized = false;
    fprintf(stderr, "Gesture detector shutdown\n");
}

bool gesture_detector_is_running(void) {
    return g_running;
}
