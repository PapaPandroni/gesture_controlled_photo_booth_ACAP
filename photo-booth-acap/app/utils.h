#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdbool.h>

// Get current timestamp as string for filenames
// Format: YYYYMMDD_HHMMSS
// buffer must be at least 16 bytes
void get_timestamp_string(char *buffer, size_t buffer_size);

// Ensure directory exists, create if necessary
// Returns 0 on success, -1 on error
int ensure_directory(const char *path);

// Calculate total size of directory contents in bytes
// Returns size in bytes, or -1 on error
long get_directory_size(const char *path);

// Check if file exists
bool file_exists(const char *path);

// Delete file with error handling
// Returns 0 on success, -1 on error
int delete_file(const char *path);

#endif