#ifndef IMAGE_HANDLER_H
#define IMAGE_HANDLER_H

#include <stddef.h>
#include <stdbool.h>

// Image capture configuration
typedef struct {
    int width;
    int height;
    int framerate;
} ImageConfig;

// Initialize image capture system
// Sets up VDO stream connection
// Returns 0 on success, -1 on error
int image_handler_init(const ImageConfig *config);

// Capture a single JPEG image
// Returns pointer to JPEG data and sets size
// Caller must free returned data
void* image_handler_capture_jpeg(size_t *size);

// Get current stream status
bool image_handler_is_running(void);

// Shutdown image capture system
void image_handler_shutdown(void);

#endif
