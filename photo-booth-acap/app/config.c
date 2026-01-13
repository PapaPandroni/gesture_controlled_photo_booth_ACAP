#include "config.h"
#include <stdio.h>
#include <string.h>
#include <jansson.h>

// Initialize configuration with default values
void config_init_defaults(AppConfig *config) {
    // Gesture detection defaults
    config->gesture.enabled = true;
    config->gesture.confidence_threshold = 0.75f;
    config->gesture.debounce_seconds = 5;
    config->gesture.detection_fps = 10;
    strncpy(config->gesture.mqtt_broker, "localhost", sizeof(config->gesture.mqtt_broker) - 1);
    config->gesture.mqtt_port = 1883;

    // People detection defaults
    config->people.enabled = true;
    config->people.auto_crop = true;
    config->people.min_crop_width = 1280;
    config->people.min_crop_height = 720;
    config->people.padding_percent = 10;
    config->people.max_people_count = 10;

    // Storage defaults
    config->storage.max_storage_mb = 100;
    config->storage.expiry_minutes = 10;
    config->storage.cleanup_interval_seconds = 60;
    config->storage.delete_after_download = false;

    // Web server defaults
    config->webserver.port = 8080;
    config->webserver.enable_cors = true;

    // Camera defaults (Q1728 maximum: 3840x2160 8MP)
    config->camera.width = 3840;
    config->camera.height = 2160;
    config->camera.framerate = 10;
}

// Load configuration from JSON file
int config_load_from_file(const char *filename, AppConfig *config) {
    json_error_t error;
    json_t *root = json_load_file(filename, 0, &error);

    if (!root) {
        fprintf(stderr, "Config error: %s (line %d)\n", error.text, error.line);
        return -1;
    }

    // Parse gesture_detection section
    json_t *gesture = json_object_get(root, "gesture_detection");
    if (gesture && json_is_object(gesture)) {
        json_t *val;

        if ((val = json_object_get(gesture, "enabled")) && json_is_boolean(val))
            config->gesture.enabled = json_boolean_value(val);

        if ((val = json_object_get(gesture, "confidence_threshold")) && json_is_number(val))
            config->gesture.confidence_threshold = (float)json_real_value(val);

        if ((val = json_object_get(gesture, "debounce_seconds")) && json_is_integer(val))
            config->gesture.debounce_seconds = (int)json_integer_value(val);

        if ((val = json_object_get(gesture, "detection_fps")) && json_is_integer(val))
            config->gesture.detection_fps = (int)json_integer_value(val);

        if ((val = json_object_get(gesture, "mqtt_broker")) && json_is_string(val))
            strncpy(config->gesture.mqtt_broker, json_string_value(val), sizeof(config->gesture.mqtt_broker) - 1);

        if ((val = json_object_get(gesture, "mqtt_port")) && json_is_integer(val))
            config->gesture.mqtt_port = (int)json_integer_value(val);
    }

    // Parse people_detection section
    json_t *people = json_object_get(root, "people_detection");
    if (people && json_is_object(people)) {
        json_t *val;

        if ((val = json_object_get(people, "enabled")) && json_is_boolean(val))
            config->people.enabled = json_boolean_value(val);

        if ((val = json_object_get(people, "auto_crop")) && json_is_boolean(val))
            config->people.auto_crop = json_boolean_value(val);

        if ((val = json_object_get(people, "min_crop_width")) && json_is_integer(val))
            config->people.min_crop_width = (int)json_integer_value(val);

        if ((val = json_object_get(people, "min_crop_height")) && json_is_integer(val))
            config->people.min_crop_height = (int)json_integer_value(val);

        if ((val = json_object_get(people, "padding_percent")) && json_is_integer(val))
            config->people.padding_percent = (int)json_integer_value(val);

        if ((val = json_object_get(people, "max_people_count")) && json_is_integer(val))
            config->people.max_people_count = (int)json_integer_value(val);
    }

    // Parse storage section
    json_t *storage = json_object_get(root, "storage");
    if (storage && json_is_object(storage)) {
        json_t *val;

        if ((val = json_object_get(storage, "max_storage_mb")) && json_is_integer(val))
            config->storage.max_storage_mb = (int)json_integer_value(val);

        if ((val = json_object_get(storage, "expiry_minutes")) && json_is_integer(val))
            config->storage.expiry_minutes = (int)json_integer_value(val);

        if ((val = json_object_get(storage, "cleanup_interval_seconds")) && json_is_integer(val))
            config->storage.cleanup_interval_seconds = (int)json_integer_value(val);

        if ((val = json_object_get(storage, "delete_after_download")) && json_is_boolean(val))
            config->storage.delete_after_download = json_boolean_value(val);
    }

    // Parse webserver section
    json_t *webserver = json_object_get(root, "webserver");
    if (webserver && json_is_object(webserver)) {
        json_t *val;

        if ((val = json_object_get(webserver, "port")) && json_is_integer(val))
            config->webserver.port = (int)json_integer_value(val);

        if ((val = json_object_get(webserver, "enable_cors")) && json_is_boolean(val))
            config->webserver.enable_cors = json_boolean_value(val);
    }

    // Parse camera section
    json_t *camera = json_object_get(root, "camera");
    if (camera && json_is_object(camera)) {
        json_t *val;

        if ((val = json_object_get(camera, "width")) && json_is_integer(val))
            config->camera.width = (int)json_integer_value(val);

        if ((val = json_object_get(camera, "height")) && json_is_integer(val))
            config->camera.height = (int)json_integer_value(val);

        if ((val = json_object_get(camera, "framerate")) && json_is_integer(val))
            config->camera.framerate = (int)json_integer_value(val);
    }

    json_decref(root);
    return 0;
}

// Validate configuration values
int config_validate(const AppConfig *config) {
    int errors = 0;

    // Validate gesture detection
    if (config->gesture.confidence_threshold < 0.0f || config->gesture.confidence_threshold > 1.0f) {
        fprintf(stderr, "Config error: confidence_threshold must be between 0.0 and 1.0\n");
        errors++;
    }
    if (config->gesture.debounce_seconds < 0 || config->gesture.debounce_seconds > 60) {
        fprintf(stderr, "Config error: debounce_seconds must be between 0 and 60\n");
        errors++;
    }
    if (config->gesture.detection_fps < 1 || config->gesture.detection_fps > 30) {
        fprintf(stderr, "Config error: detection_fps must be between 1 and 30\n");
        errors++;
    }

    // Validate people detection
    if (config->people.min_crop_width < 320 || config->people.min_crop_width > 3840) {
        fprintf(stderr, "Config error: min_crop_width must be between 320 and 3840\n");
        errors++;
    }
    if (config->people.min_crop_height < 240 || config->people.min_crop_height > 2160) {
        fprintf(stderr, "Config error: min_crop_height must be between 240 and 2160\n");
        errors++;
    }
    if (config->people.padding_percent < 0 || config->people.padding_percent > 50) {
        fprintf(stderr, "Config error: padding_percent must be between 0 and 50\n");
        errors++;
    }
    if (config->people.max_people_count < 1 || config->people.max_people_count > 20) {
        fprintf(stderr, "Config error: max_people_count must be between 1 and 20\n");
        errors++;
    }

    // Validate storage
    if (config->storage.max_storage_mb < 10 || config->storage.max_storage_mb > 1000) {
        fprintf(stderr, "Config error: max_storage_mb must be between 10 and 1000\n");
        errors++;
    }
    if (config->storage.expiry_minutes < 1 || config->storage.expiry_minutes > 1440) {
        fprintf(stderr, "Config error: expiry_minutes must be between 1 and 1440 (24 hours)\n");
        errors++;
    }
    if (config->storage.cleanup_interval_seconds < 10 || config->storage.cleanup_interval_seconds > 3600) {
        fprintf(stderr, "Config error: cleanup_interval_seconds must be between 10 and 3600\n");
        errors++;
    }

    // Validate webserver
    if (config->webserver.port < 1024 || config->webserver.port > 65535) {
        fprintf(stderr, "Config error: port must be between 1024 and 65535\n");
        errors++;
    }

    // Validate camera
    if (config->camera.width < 640 || config->camera.width > 4096) {
        fprintf(stderr, "Config error: camera width must be between 640 and 4096\n");
        errors++;
    }
    if (config->camera.height < 480 || config->camera.height > 2160) {
        fprintf(stderr, "Config error: camera height must be between 480 and 2160\n");
        errors++;
    }
    if (config->camera.framerate < 1 || config->camera.framerate > 30) {
        fprintf(stderr, "Config error: framerate must be between 1 and 30\n");
        errors++;
    }

    return errors > 0 ? -1 : 0;
}

// Print configuration (for debugging)
void config_print(const AppConfig *config) {
    printf("=== Photo Booth Configuration ===\n");
    printf("Gesture Detection:\n");
    printf("  enabled: %s\n", config->gesture.enabled ? "true" : "false");
    printf("  confidence_threshold: %.2f\n", config->gesture.confidence_threshold);
    printf("  debounce_seconds: %d\n", config->gesture.debounce_seconds);
    printf("  detection_fps: %d\n", config->gesture.detection_fps);

    printf("People Detection:\n");
    printf("  enabled: %s\n", config->people.enabled ? "true" : "false");
    printf("  auto_crop: %s\n", config->people.auto_crop ? "true" : "false");
    printf("  min_crop_width: %d\n", config->people.min_crop_width);
    printf("  min_crop_height: %d\n", config->people.min_crop_height);
    printf("  padding_percent: %d\n", config->people.padding_percent);
    printf("  max_people_count: %d\n", config->people.max_people_count);

    printf("Storage:\n");
    printf("  max_storage_mb: %d\n", config->storage.max_storage_mb);
    printf("  expiry_minutes: %d\n", config->storage.expiry_minutes);
    printf("  cleanup_interval_seconds: %d\n", config->storage.cleanup_interval_seconds);
    printf("  delete_after_download: %s\n", config->storage.delete_after_download ? "true" : "false");

    printf("Web Server:\n");
    printf("  port: %d\n", config->webserver.port);
    printf("  enable_cors: %s\n", config->webserver.enable_cors ? "true" : "false");

    printf("Camera:\n");
    printf("  resolution: %dx%d\n", config->camera.width, config->camera.height);
    printf("  framerate: %d fps\n", config->camera.framerate);
    printf("================================\n");
}