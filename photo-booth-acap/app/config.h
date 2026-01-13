#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

// Gesture detection configuration
typedef struct {
    bool enabled;
    float confidence_threshold;
    int debounce_seconds;
    int detection_fps;
    char mqtt_broker[256];
    int mqtt_port;
} GestureConfig;

// People detection configuration
typedef struct {
    bool enabled;
    bool auto_crop;
    int min_crop_width;
    int min_crop_height;
    int padding_percent;
    int max_people_count;
} PeopleConfig;

// Storage configuration
typedef struct {
    int max_storage_mb;
    int expiry_minutes;
    int cleanup_interval_seconds;
    bool delete_after_download;
} StorageConfig;

// Web server configuration
typedef struct {
    int port;
    bool enable_cors;
} WebServerConfig;

// Camera configuration
typedef struct {
    int width;
    int height;
    int framerate;
} CameraConfig;

// Main application configuration
typedef struct {
    GestureConfig gesture;
    PeopleConfig people;
    StorageConfig storage;
    WebServerConfig webserver;
    CameraConfig camera;
} AppConfig;

// Initialize configuration with defaults
void config_init_defaults(AppConfig *config);

// Load configuration from JSON file
int config_load_from_file(const char *filename, AppConfig *config);

// Validate configuration values
int config_validate(const AppConfig *config);

// Print configuration (for debugging)
void config_print(const AppConfig *config);

#endif