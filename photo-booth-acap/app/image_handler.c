#include "image_handler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <glib.h>
#include <vdo-stream.h>
#include <vdo-map.h>
#include <vdo-error.h>
#include <vdo-types.h>

// Global state
static VdoStream *g_stream = NULL;
static bool g_initialized = false;

// Initialize image capture system
int image_handler_init(const ImageConfig *config) {
    if (g_initialized) {
        fprintf(stderr, "Image handler already initialized\n");
        return -1;
    }

    if (config == NULL) {
        fprintf(stderr, "Image handler init: NULL config\n");
        return -1;
    }

    GError *error = NULL;
    VdoMap *settings = vdo_map_new();
    if (!settings) {
        fprintf(stderr, "Failed to create VDO map\n");
        return -1;
    }

    // Configure for JPEG format
    vdo_map_set_uint32(settings, "format", VDO_FORMAT_JPEG);
    vdo_map_set_uint32(settings, "width", config->width);
    vdo_map_set_uint32(settings, "height", config->height);
    vdo_map_set_uint32(settings, "framerate", config->framerate);

    // Create VDO stream
    g_stream = vdo_stream_new(settings, NULL, &error);
    g_object_unref(settings);

    if (!g_stream) {
        fprintf(stderr, "Failed to create VDO stream: %s\n",
                error ? error->message : "unknown error");
        if (error) g_error_free(error);
        return -1;
    }

    // Start the stream
    if (!vdo_stream_start(g_stream, &error)) {
        fprintf(stderr, "Failed to start VDO stream: %s\n",
                error ? error->message : "unknown error");
        if (error) g_error_free(error);
        g_object_unref(g_stream);
        g_stream = NULL;
        return -1;
    }

    g_initialized = true;
    printf("Image handler initialized: %dx%d @ %d fps (JPEG)\n",
           config->width, config->height, config->framerate);

    return 0;
}

// Capture a single JPEG image
void* image_handler_capture_jpeg(size_t *size) {
    if (!g_initialized || !g_stream) {
        fprintf(stderr, "Image handler not initialized\n");
        *size = 0;
        return NULL;
    }

    GError *error = NULL;
    VdoBuffer *buffer = NULL;
    void *jpeg_data = NULL;

    // Get a frame from the stream
    buffer = vdo_stream_get_buffer(g_stream, &error);

    if (!buffer) {
        if (error) {
            fprintf(stderr, "Failed to get buffer: %s\n", error->message);
            g_error_free(error);
        } else {
            fprintf(stderr, "Failed to get buffer: unknown error\n");
        }
        *size = 0;
        return NULL;
    }

    // Get frame from buffer
    VdoFrame *frame = vdo_buffer_get_frame(buffer);
    if (!frame) {
        fprintf(stderr, "Failed to get frame from buffer\n");
        vdo_stream_buffer_unref(g_stream, &buffer, NULL);
        *size = 0;
        return NULL;
    }

    // Get frame data
    gpointer data = vdo_buffer_get_data(buffer);
    if (!data) {
        fprintf(stderr, "Failed to get data from buffer\n");
        vdo_stream_buffer_unref(g_stream, &buffer, NULL);
        *size = 0;
        return NULL;
    }

    // Get frame size
    size_t frame_size = vdo_frame_get_size(frame);

    // Allocate and copy JPEG data
    jpeg_data = malloc(frame_size);
    if (!jpeg_data) {
        fprintf(stderr, "Failed to allocate memory for JPEG data\n");
        vdo_stream_buffer_unref(g_stream, &buffer, NULL);
        *size = 0;
        return NULL;
    }

    memcpy(jpeg_data, data, frame_size);
    *size = frame_size;

    // Release the buffer
    vdo_stream_buffer_unref(g_stream, &buffer, NULL);

    printf("Captured JPEG frame: %zu bytes\n", frame_size);

    return jpeg_data;
}

// Get current stream status
bool image_handler_is_running(void) {
    return g_initialized && g_stream != NULL;
}

// Shutdown image capture system
void image_handler_shutdown(void) {
    if (g_stream) {
        vdo_stream_stop(g_stream);
        g_object_unref(g_stream);
        g_stream = NULL;
    }

    if (g_initialized) {
        printf("Image handler shutdown\n");
        g_initialized = false;
    }
}
