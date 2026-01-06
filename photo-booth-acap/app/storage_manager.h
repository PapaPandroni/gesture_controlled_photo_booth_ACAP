#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include "config.h"
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

// Storage directory path
#define STORAGE_DIR "/tmp/photo_booth"

// File metadata for tracking
typedef struct {
    char filename[256];
    char filepath[512];
    time_t created_time;
    size_t size_bytes;
} FileInfo;

// Initialize storage system
// Creates directory, sets up initial state
// Returns 0 on success, -1 on error
int storage_init(const StorageConfig *config);

// Save photo data to storage
// Generates unique filename, writes data
// Returns filepath on success, NULL on error (caller must free)
char* storage_save_photo(const void *data, size_t size);

// Get list of all stored photos
// Returns array of FileInfo, sets count
// Caller must free returned array
FileInfo* storage_list_photos(int *count);

// Delete specific photo by filename
// Returns 0 on success, -1 on error
int storage_delete_photo(const char *filename);

// Run cleanup: remove expired photos and enforce quota
// Should be called periodically
// Returns number of files deleted, -1 on error
int storage_cleanup(const StorageConfig *config);

// Get current storage usage in bytes
long storage_get_usage(void);

// Thread control for automatic cleanup
int storage_start_cleanup_thread(const StorageConfig *config);
void storage_stop_cleanup_thread(void);

// Shutdown storage system
void storage_shutdown(void);

#endif
