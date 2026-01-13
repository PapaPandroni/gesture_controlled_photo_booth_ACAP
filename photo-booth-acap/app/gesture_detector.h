// Photo Booth ACAP - Gesture detector
#ifndef GESTURE_DETECTOR_H
#define GESTURE_DETECTOR_H

#include <stdbool.h>

// Gesture types
typedef enum {
    GESTURE_NONE = 0,
    GESTURE_THUMBS_UP,
    GESTURE_PEACE,
    GESTURE_PALM
} GestureType;

// Callback when gesture is detected
typedef void (*GestureCallback)(GestureType gesture, int confidence);

// Configuration
typedef struct {
    bool enabled;
    int confidence_threshold;  // 0-100
    int debounce_ms;           // Cooldown between triggers
    char mqtt_broker[256];
    int mqtt_port;
    char mqtt_topic[256];      // e.g., "detectx/detection/SERIAL"
} GestureDetectorConfig;

// Initialize gesture detector
int gesture_detector_init(const GestureDetectorConfig *config);

// Set callback for gesture detection
void gesture_detector_set_callback(GestureCallback callback);

// Start listening for gestures
int gesture_detector_start(void);

// Stop gesture detector
void gesture_detector_stop(void);

// Shutdown and cleanup
void gesture_detector_shutdown(void);

// Check if running
bool gesture_detector_is_running(void);

#endif
