#include "qr_generator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static bool g_initialized = false;

// QR Code Version 5 (37x37) with Error Correction Level L (Low - 7%)
#define QR_VERSION 5
#define QR_SIZE 37
#define QR_MAX_DATA_BYTES 108

// Galois Field operations for Reed-Solomon
#define GF_SIZE 256
static uint8_t gf_exp[GF_SIZE * 2];
static uint8_t gf_log[GF_SIZE];

// Initialize Galois Field tables for GF(2^8)
static void init_gf_tables(void) {
    uint16_t x = 1;
    for (int i = 0; i < GF_SIZE; i++) {
        gf_exp[i] = (uint8_t)x;
        gf_log[x] = (uint8_t)i;
        x <<= 1;
        if (x & 0x100) {
            x ^= 0x11D; // Primitive polynomial x^8 + x^4 + x^3 + x^2 + 1
        }
    }
    // Extend table for convenience
    for (int i = GF_SIZE; i < GF_SIZE * 2; i++) {
        gf_exp[i] = gf_exp[i - GF_SIZE];
    }
}

// GF multiplication
static uint8_t gf_mul(uint8_t a, uint8_t b) {
    if (a == 0 || b == 0) return 0;
    return gf_exp[gf_log[a] + gf_log[b]];
}

// Reed-Solomon error correction code generation
// For Version 5, Level L: 18 error correction codewords
#define ECC_CODEWORDS 18
static const uint8_t generator_poly[ECC_CODEWORDS + 1] = {
    1, 216, 194, 159, 111, 199, 94, 95, 113, 157, 193,
    177, 3, 91, 191, 95, 11, 0, 121
};

static void generate_ecc(const uint8_t *data, int data_len, uint8_t *ecc) {
    memset(ecc, 0, ECC_CODEWORDS);

    for (int i = 0; i < data_len; i++) {
        uint8_t feedback = data[i] ^ ecc[0];

        memmove(ecc, ecc + 1, ECC_CODEWORDS - 1);
        ecc[ECC_CODEWORDS - 1] = 0;

        if (feedback != 0) {
            for (int j = 0; j < ECC_CODEWORDS; j++) {
                ecc[j] ^= gf_mul(generator_poly[j + 1], feedback);
            }
        }
    }
}

// QR code module (pixel) states
typedef enum {
    MODULE_EMPTY = 0,
    MODULE_BLACK = 1,
    MODULE_WHITE = 2,
    MODULE_RESERVED = 3
} ModuleState;

// QR code matrix
typedef struct {
    ModuleState modules[QR_SIZE][QR_SIZE];
    bool function_mask[QR_SIZE][QR_SIZE];
} QRMatrix;

// Set module if not already set by function pattern
static void set_module(QRMatrix *qr, int x, int y, bool black) {
    if (x >= 0 && x < QR_SIZE && y >= 0 && y < QR_SIZE && !qr->function_mask[y][x]) {
        qr->modules[y][x] = black ? MODULE_BLACK : MODULE_WHITE;
    }
}

// Set module for function patterns
static void set_function_module(QRMatrix *qr, int x, int y, bool black) {
    if (x >= 0 && x < QR_SIZE && y >= 0 && y < QR_SIZE) {
        qr->modules[y][x] = black ? MODULE_BLACK : MODULE_WHITE;
        qr->function_mask[y][x] = true;
    }
}

// Draw finder pattern (top-left, top-right, bottom-left corners)
static void draw_finder_pattern(QRMatrix *qr, int x, int y) {
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            int dist = (abs(dx) > abs(dy)) ? abs(dx) : abs(dy);
            bool black = (dist != 2 && dist != 4);
            set_function_module(qr, x + dx, y + dy, black);
        }
    }
}

// Draw alignment pattern (for Version 2: center at 18,18)
static void draw_alignment_pattern(QRMatrix *qr, int x, int y) {
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            int dist = (abs(dx) > abs(dy)) ? abs(dx) : abs(dy);
            bool black = (dist != 1);
            set_function_module(qr, x + dx, y + dy, black);
        }
    }
}

// Draw timing patterns
static void draw_timing_patterns(QRMatrix *qr) {
    for (int i = 8; i < QR_SIZE - 8; i++) {
        bool black = (i % 2 == 0);
        set_function_module(qr, 6, i, black);
        set_function_module(qr, i, 6, black);
    }
}

// Place data bits in the matrix
static void place_data_bits(QRMatrix *qr, const uint8_t *data, int data_bits) {
    int bit_idx = 0;

    // Zig-zag pattern, right to left
    for (int right = QR_SIZE - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5; // Skip timing column

        for (int vert = 0; vert < QR_SIZE; vert++) {
            for (int j = 0; j < 2; j++) {
                int x = right - j;
                int y = ((right + 1) & 2) ? (QR_SIZE - 1 - vert) : vert;

                if (!qr->function_mask[y][x] && bit_idx < data_bits) {
                    bool black = (data[bit_idx / 8] >> (7 - (bit_idx % 8))) & 1;
                    set_module(qr, x, y, black);
                    bit_idx++;
                }
            }
        }
    }
}

// Initialize QR code generator
int qr_generator_init(void) {
    if (g_initialized) {
        fprintf(stderr, "QR generator already initialized\n");
        return -1;
    }

    init_gf_tables();
    g_initialized = true;
    printf("QR generator initialized (custom implementation)\n");
    return 0;
}

// Generate QR code as SVG
QRCode qr_generator_create(const char *url, int scale) {
    QRCode result = {NULL, 0};

    if (!g_initialized) {
        fprintf(stderr, "QR generator not initialized\n");
        return result;
    }

    if (!url) {
        fprintf(stderr, "NULL URL provided\n");
        return result;
    }

    int url_len = strlen(url);
    if (url_len > QR_MAX_DATA_BYTES - 3) {
        fprintf(stderr, "URL too long (max %d chars, got %d)\n",
                QR_MAX_DATA_BYTES - 3, url_len);
        return result;
    }

    // Create data stream: mode indicator (4 bits) + count (8 bits) + data
    uint8_t data_buffer[QR_MAX_DATA_BYTES + ECC_CODEWORDS];
    int bit_pos = 0;

    // Mode indicator: 0100 = Byte mode
    data_buffer[0] = 0x40;
    bit_pos = 4;

    // Character count (8 bits for Version 2 byte mode)
    data_buffer[0] |= (url_len >> 4) & 0x0F;
    data_buffer[1] = (url_len << 4) & 0xF0;
    bit_pos = 12;

    // Data bytes
    for (int i = 0; i < url_len; i++) {
        int byte_pos = bit_pos / 8;
        int bit_offset = bit_pos % 8;

        if (bit_offset == 0) {
            data_buffer[byte_pos] = url[i];
        } else {
            data_buffer[byte_pos] |= (url[i] >> bit_offset);
            data_buffer[byte_pos + 1] = (url[i] << (8 - bit_offset)) & 0xFF;
        }
        bit_pos += 8;
    }

    // Terminator (0000) and pad to byte boundary
    int data_bytes = (bit_pos + 7) / 8;
    if (bit_pos % 8 != 0) {
        int byte_pos = bit_pos / 8;
        data_buffer[byte_pos] &= (0xFF << (8 - (bit_pos % 8)));
    }

    // Pad bytes (alternating 0xEC and 0x11)
    for (int i = data_bytes; i < QR_MAX_DATA_BYTES; i++) {
        data_buffer[i] = ((i - data_bytes) % 2 == 0) ? 0xEC : 0x11;
    }

    // Generate error correction codes
    uint8_t ecc[ECC_CODEWORDS];
    generate_ecc(data_buffer, QR_MAX_DATA_BYTES, ecc);

    // Append ECC to data
    memcpy(data_buffer + QR_MAX_DATA_BYTES, ecc, ECC_CODEWORDS);
    int total_bytes = QR_MAX_DATA_BYTES + ECC_CODEWORDS;

    // Create QR matrix
    QRMatrix qr;
    memset(&qr, 0, sizeof(qr));

    // Draw function patterns
    draw_finder_pattern(&qr, 3, 3);                     // Top-left
    draw_finder_pattern(&qr, QR_SIZE - 4, 3);           // Top-right
    draw_finder_pattern(&qr, 3, QR_SIZE - 4);           // Bottom-left
    draw_alignment_pattern(&qr, 30, 30);                 // Center (Version 5)
    draw_timing_patterns(&qr);

    // Dark module (always present)
    set_function_module(&qr, 8, QR_SIZE - 8, true);

    // Format information (placeholder - mask pattern 000, Level L)
    // Top-left format string
    uint16_t format = 0x5412; // Pre-calculated for Level L, mask 000
    for (int i = 0; i < 6; i++) {
        set_function_module(&qr, 8, i, (format >> i) & 1);
    }
    set_function_module(&qr, 8, 7, (format >> 6) & 1);
    set_function_module(&qr, 8, 8, (format >> 7) & 1);
    set_function_module(&qr, 7, 8, (format >> 8) & 1);
    for (int i = 9; i < 15; i++) {
        set_function_module(&qr, 14 - i, 8, (format >> i) & 1);
    }

    // Place data
    place_data_bits(&qr, data_buffer, total_bytes * 8);

    // Generate SVG
    if (scale < 1) scale = 1;
    int img_size = QR_SIZE * scale;
    int svg_size = img_size + 8 * scale; // Add quiet zone (4 modules on each side)

    // Allocate SVG string
    size_t svg_capacity = 2048 + (QR_SIZE * QR_SIZE * 50);
    char *svg = malloc(svg_capacity);
    if (!svg) {
        fprintf(stderr, "Failed to allocate SVG buffer\n");
        return result;
    }

    int pos = snprintf(svg, svg_capacity,
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" "
        "viewBox=\"0 0 %d %d\">\n"
        "<rect width=\"%d\" height=\"%d\" fill=\"#ffffff\"/>\n",
        svg_size, svg_size, svg_size, svg_size);

    // Draw black modules
    for (int y = 0; y < QR_SIZE; y++) {
        for (int x = 0; x < QR_SIZE; x++) {
            if (qr.modules[y][x] == MODULE_BLACK) {
                int px = (x + 4) * scale;
                int py = (y + 4) * scale;
                pos += snprintf(svg + pos, svg_capacity - pos,
                    "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"#000000\"/>\n",
                    px, py, scale, scale);
            }
        }
    }

    pos += snprintf(svg + pos, svg_capacity - pos, "</svg>\n");

    result.data = svg;
    result.size = pos;

    printf("Generated QR code: %dx%d, %zu bytes (SVG)\n", QR_SIZE, QR_SIZE, result.size);

    return result;
}

// Free QR code data
void qr_generator_free(QRCode *qr) {
    if (qr && qr->data) {
        free(qr->data);
        qr->data = NULL;
        qr->size = 0;
    }
}

// Shutdown QR code generator
void qr_generator_shutdown(void) {
    if (g_initialized) {
        printf("QR generator shutdown\n");
        g_initialized = false;
    }
}
