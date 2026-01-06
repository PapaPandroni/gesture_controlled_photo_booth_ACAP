#include "storage_manager.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>

// Global configuration
static StorageConfig g_config;
static bool g_initialized = false;

// Cleanup thread state
static pthread_t g_cleanup_thread;
static bool g_cleanup_running = false;
static pthread_mutex_t g_cleanup_mutex = PTHREAD_MUTEX_INITIALIZER;

// Initialize storage system
int storage_init(const StorageConfig *config) {
    if (config == NULL) {
        fprintf(stderr, "Storage init: NULL config\n");
        return -1;
    }

    // Save configuration
    memcpy(&g_config, config, sizeof(StorageConfig));

    // Create storage directory
    if (ensure_directory(STORAGE_DIR) != 0) {
        fprintf(stderr, "Failed to create storage directory: %s\n", STORAGE_DIR);
        return -1;
    }

    g_initialized = true;
    printf("Storage initialized: %s (max: %d MB, expiry: %d min)\n",
           STORAGE_DIR, g_config.max_storage_mb, g_config.expiry_minutes);

    return 0;
}

// Save photo data to storage
char* storage_save_photo(const void *data, size_t size) {
    if (!g_initialized) {
        fprintf(stderr, "Storage not initialized\n");
        return NULL;
    }

    if (data == NULL || size == 0) {
        fprintf(stderr, "Invalid photo data\n");
        return NULL;
    }

    // Generate unique filename with timestamp
    char timestamp[32];
    get_timestamp_string(timestamp, sizeof(timestamp));

    char filename[256];
    snprintf(filename, sizeof(filename), "photo_%s.jpg", timestamp);

    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/%s", STORAGE_DIR, filename);

    // Write photo data to file
    FILE *fp = fopen(filepath, "wb");
    if (fp == NULL) {
        fprintf(stderr, "Failed to create photo file: %s\n", strerror(errno));
        return NULL;
    }

    size_t written = fwrite(data, 1, size, fp);
    fclose(fp);

    if (written != size) {
        fprintf(stderr, "Failed to write complete photo data\n");
        unlink(filepath);
        return NULL;
    }

    printf("Photo saved: %s (%zu bytes)\n", filename, size);

    // Return copy of filepath
    return strdup(filepath);
}

// Get list of all stored photos
FileInfo* storage_list_photos(int *count) {
    if (!g_initialized) {
        fprintf(stderr, "Storage not initialized\n");
        *count = 0;
        return NULL;
    }

    DIR *dir = opendir(STORAGE_DIR);
    if (dir == NULL) {
        fprintf(stderr, "Failed to open storage directory: %s\n", strerror(errno));
        *count = 0;
        return NULL;
    }

    // Count files first
    int file_count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;
        if (strstr(entry->d_name, ".jpg") != NULL) {
            file_count++;
        }
    }

    if (file_count == 0) {
        closedir(dir);
        *count = 0;
        return NULL;
    }

    // Allocate array
    FileInfo *files = malloc(sizeof(FileInfo) * file_count);
    if (files == NULL) {
        closedir(dir);
        *count = 0;
        return NULL;
    }

    // Populate array
    rewinddir(dir);
    int index = 0;
    while ((entry = readdir(dir)) != NULL && index < file_count) {
        if (entry->d_name[0] == '.') continue;
        if (strstr(entry->d_name, ".jpg") == NULL) continue;

        char filepath[512];
        snprintf(filepath, sizeof(filepath), "%s/%s", STORAGE_DIR, entry->d_name);

        struct stat st;
        if (stat(filepath, &st) == 0) {
            strncpy(files[index].filename, entry->d_name, sizeof(files[index].filename) - 1);
            strncpy(files[index].filepath, filepath, sizeof(files[index].filepath) - 1);
            files[index].created_time = st.st_mtime;
            files[index].size_bytes = st.st_size;
            index++;
        }
    }

    closedir(dir);
    *count = index;
    return files;
}

// Delete specific photo by filename
int storage_delete_photo(const char *filename) {
    if (!g_initialized) {
        fprintf(stderr, "Storage not initialized\n");
        return -1;
    }

    if (filename == NULL) {
        fprintf(stderr, "NULL filename\n");
        return -1;
    }

    char filepath[512];
    snprintf(filepath, sizeof(filepath), "%s/%s", STORAGE_DIR, filename);

    if (delete_file(filepath) != 0) {
        return -1;
    }

    printf("Photo deleted: %s\n", filename);
    return 0;
}

// Run cleanup: remove expired photos and enforce quota
int storage_cleanup(const StorageConfig *config) {
    if (!g_initialized) {
        fprintf(stderr, "Storage not initialized\n");
        return -1;
    }

    if (config == NULL) {
        config = &g_config;
    }

    int deleted_count = 0;
    time_t now = time(NULL);
    time_t expiry_threshold = now - (config->expiry_minutes * 60);

    // Get all photos
    int photo_count = 0;
    FileInfo *photos = storage_list_photos(&photo_count);

    if (photos == NULL || photo_count == 0) {
        return 0;  // Nothing to clean
    }

    // Delete expired photos
    for (int i = 0; i < photo_count; i++) {
        if (photos[i].created_time < expiry_threshold) {
            if (storage_delete_photo(photos[i].filename) == 0) {
                deleted_count++;
            }
        }
    }

    // Check storage quota
    long current_usage = get_directory_size(STORAGE_DIR);
    long max_usage = (long)config->max_storage_mb * 1024 * 1024;

    if (current_usage > max_usage) {
        printf("Storage quota exceeded (%ld > %ld bytes), cleaning oldest files\n",
               current_usage, max_usage);

        // Sort photos by creation time (oldest first)
        for (int i = 0; i < photo_count - 1; i++) {
            for (int j = i + 1; j < photo_count; j++) {
                if (photos[i].created_time > photos[j].created_time) {
                    FileInfo temp = photos[i];
                    photos[i] = photos[j];
                    photos[j] = temp;
                }
            }
        }

        // Delete oldest photos until under quota
        for (int i = 0; i < photo_count && current_usage > max_usage; i++) {
            if (storage_delete_photo(photos[i].filename) == 0) {
                current_usage -= photos[i].size_bytes;
                deleted_count++;
            }
        }
    }

    free(photos);

    if (deleted_count > 0) {
        printf("Cleanup complete: %d photos deleted\n", deleted_count);
    }

    return deleted_count;
}

// Cleanup thread function
static void* cleanup_thread_func(void *arg) {
    const StorageConfig *config = (const StorageConfig *)arg;

    printf("Cleanup thread started (interval: %d seconds)\n",
           config->cleanup_interval_seconds);

    while (g_cleanup_running) {
        // Sleep in small increments for responsive shutdown
        for (int i = 0; i < config->cleanup_interval_seconds && g_cleanup_running; i++) {
            sleep(1);
        }

        if (!g_cleanup_running) break;

        // Run cleanup with mutex protection
        pthread_mutex_lock(&g_cleanup_mutex);
        int deleted = storage_cleanup(config);
        pthread_mutex_unlock(&g_cleanup_mutex);

        if (deleted > 0) {
            printf("Automatic cleanup: %d files deleted\n", deleted);
        }
    }

    printf("Cleanup thread stopped\n");
    return NULL;
}

// Start automatic cleanup thread
int storage_start_cleanup_thread(const StorageConfig *config) {
    if (!g_initialized) {
        fprintf(stderr, "Storage not initialized\n");
        return -1;
    }

    if (g_cleanup_running) {
        fprintf(stderr, "Cleanup thread already running\n");
        return -1;
    }

    if (config == NULL) {
        config = &g_config;
    }

    g_cleanup_running = true;

    if (pthread_create(&g_cleanup_thread, NULL, cleanup_thread_func,
                       (void*)config) != 0) {
        fprintf(stderr, "Failed to create cleanup thread\n");
        g_cleanup_running = false;
        return -1;
    }

    return 0;
}

// Stop automatic cleanup thread
void storage_stop_cleanup_thread(void) {
    if (!g_cleanup_running) {
        return;
    }

    g_cleanup_running = false;
    pthread_join(g_cleanup_thread, NULL);
}

// Get current storage usage in bytes
long storage_get_usage(void) {
    if (!g_initialized) {
        return -1;
    }

    return get_directory_size(STORAGE_DIR);
}

// Shutdown storage system
void storage_shutdown(void) {
    if (g_initialized) {
        printf("Storage shutdown\n");
        g_initialized = false;
    }
}
