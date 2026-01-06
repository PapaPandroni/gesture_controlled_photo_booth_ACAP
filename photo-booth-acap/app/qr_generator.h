#ifndef QR_GENERATOR_H
#define QR_GENERATOR_H

#include <stddef.h>
#include <stdbool.h>

// QR code generation result (SVG format)
typedef struct {
    char *data;      // SVG XML string
    size_t size;     // Size in bytes
} QRCode;

// Initialize QR code generator
// Returns 0 on success, -1 on error
int qr_generator_init(void);

// Generate QR code as SVG from URL string
// Returns QRCode struct with allocated SVG data
// Caller must free result.data when done
// Maximum URL length: 105 characters (Version 5)
QRCode qr_generator_create(const char *url, int scale);

// Free QR code data
void qr_generator_free(QRCode *qr);

// Shutdown QR code generator
void qr_generator_shutdown(void);

#endif
