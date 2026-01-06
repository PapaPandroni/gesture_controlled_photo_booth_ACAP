#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdbool.h>
#include <unistd.h>
#include "config.h"
#include "storage_manager.h"
#include "image_handler.h"
#include "qr_generator.h"
#include "webserver.h"

static volatile bool g_running = true;
static AppConfig g_config;

static void signal_handler(int signum) {
    if (signum == SIGTERM || signum == SIGINT) {
        printf("Received signal %d, shutting down...\n", signum);
        g_running = false;
        webserver_stop();
    }
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    int ret = 0;

    // Setup signal handlers
    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);

    printf("=== Photo Booth ACAP Starting ===\n");

    // Load configuration
    config_init_defaults(&g_config);

    if (config_load_from_file("./config.json", &g_config) != 0) {
        fprintf(stderr, "Warning: Could not load config.json, using defaults\n");
    }

    if (config_validate(&g_config) != 0) {
        fprintf(stderr, "Error: Invalid configuration\n");
        return 1;
    }

    config_print(&g_config);
    printf("\n");

    // Initialize storage
    if (storage_init(&g_config.storage) != 0) {
        fprintf(stderr, "Error: Failed to initialize storage\n");
        return 1;
    }
    printf("Storage initialized at /tmp/photo_booth\n");

    // Start automatic cleanup thread
    if (storage_start_cleanup_thread(&g_config.storage) != 0) {
        fprintf(stderr, "Warning: Failed to start cleanup thread\n");
        // Continue anyway - cleanup can still be triggered manually
    } else {
        printf("Cleanup thread started (interval: %d seconds)\n",
               g_config.storage.cleanup_interval_seconds);
    }

    // Initialize image handler with camera config
    ImageConfig img_config = {
        .width = g_config.camera.width,
        .height = g_config.camera.height,
        .framerate = g_config.camera.framerate
    };

    if (image_handler_init(&img_config) != 0) {
        fprintf(stderr, "Error: Failed to initialize camera\n");
        storage_shutdown();
        return 1;
    }
    printf("Camera initialized (%dx%d @ %dfps)\n",
           img_config.width, img_config.height, img_config.framerate);

    // Initialize QR generator
    if (qr_generator_init() != 0) {
        fprintf(stderr, "Warning: Failed to initialize QR generator\n");
        // Continue anyway - QR codes are optional
    } else {
        printf("QR generator initialized\n");
    }

    // Initialize web server
    if (webserver_init(&g_config.webserver, true) != 0) {
        fprintf(stderr, "Error: Failed to initialize web server\n");
        ret = 1;
        goto cleanup;
    }

    printf("\n=== Photo Booth ACAP Ready ===\n");
    printf("Access gallery at: http://<camera-ip>/local/photo_booth/index.cgi\n");
    printf("Capture photo at: http://<camera-ip>/local/photo_booth/capture.cgi\n");
    printf("\n");

    // Start web server (blocks until signal received)
    if (webserver_start() != 0) {
        fprintf(stderr, "Error: Web server failed\n");
        ret = 1;
    }

cleanup:
    printf("\n=== Photo Booth ACAP Shutting Down ===\n");
    webserver_shutdown();
    qr_generator_shutdown();
    image_handler_shutdown();
    storage_stop_cleanup_thread();
    storage_shutdown();
    printf("Shutdown complete\n");

    return ret;
}
