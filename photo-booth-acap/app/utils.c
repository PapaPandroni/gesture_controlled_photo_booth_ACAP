#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>

// Get current timestamp as string for filenames
void get_timestamp_string(char *buffer, size_t buffer_size) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    if (tm_info == NULL) {
        snprintf(buffer, buffer_size, "00000000_000000");
        return;
    }

    snprintf(buffer, buffer_size, "%04d%02d%02d_%02d%02d%02d",
             tm_info->tm_year + 1900,
             tm_info->tm_mon + 1,
             tm_info->tm_mday,
             tm_info->tm_hour,
             tm_info->tm_min,
             tm_info->tm_sec);
}

// Ensure directory exists, create if necessary
int ensure_directory(const char *path) {
    struct stat st;

    // Check if directory already exists
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            return 0;  // Directory exists
        } else {
            fprintf(stderr, "Error: %s exists but is not a directory\n", path);
            return -1;
        }
    }

    // Create directory with rwxr-xr-x permissions (0755)
    if (mkdir(path, 0755) != 0) {
        fprintf(stderr, "Error creating directory %s: %s\n", path, strerror(errno));
        return -1;
    }

    return 0;
}

// Calculate total size of directory contents in bytes
long get_directory_size(const char *path) {
    DIR *dir = opendir(path);
    if (dir == NULL) {
        fprintf(stderr, "Error opening directory %s: %s\n", path, strerror(errno));
        return -1;
    }

    long total_size = 0;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char filepath[512];
        snprintf(filepath, sizeof(filepath), "%s/%s", path, entry->d_name);

        struct stat st;
        if (stat(filepath, &st) == 0) {
            if (S_ISREG(st.st_mode)) {
                total_size += st.st_size;
            }
        }
    }

    closedir(dir);
    return total_size;
}

// Check if file exists
bool file_exists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0);
}

// Delete file with error handling
int delete_file(const char *path) {
    if (unlink(path) != 0) {
        if (errno != ENOENT) {  // Don't error if file doesn't exist
            fprintf(stderr, "Error deleting file %s: %s\n", path, strerror(errno));
            return -1;
        }
    }
    return 0;
}