#include "webserver.h"
#include "storage_manager.h"
#include "image_handler.h"
#include "qr_generator.h"
#include <fcgi_stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>

static WebServerConfig g_config;
static bool g_initialized = false;
static bool g_running = false;
static bool g_components_ready = false;

// Parse query string to get parameter value
static char* get_query_param(const char *query_string, const char *param_name) {
    if (!query_string || !param_name) return NULL;

    char *param = strstr(query_string, param_name);
    if (!param) return NULL;

    param += strlen(param_name);
    if (*param != '=') return NULL;
    param++;

    // Find end of value (& or end of string)
    char *end = strchr(param, '&');
    size_t len = end ? (size_t)(end - param) : strlen(param);

    char *value = malloc(len + 1);
    if (!value) return NULL;

    strncpy(value, param, len);
    value[len] = '\0';

    return value;
}

// URL decode helper
static void url_decode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if ((*src == '%') &&
            ((a = src[1]) && (b = src[2])) &&
            (isxdigit(a) && isxdigit(b))) {
            if (a >= 'a') a -= 'a'-'A';
            if (a >= 'A') a -= ('A' - 10);
            else a -= '0';
            if (b >= 'a') b -= 'a'-'A';
            if (b >= 'A') b -= ('A' - 10);
            else b -= '0';
            *dst++ = 16*a+b;
            src+=3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst++ = '\0';
}

// Handle index.cgi - list all photos
static void handle_index(void) {
    int count;
    FileInfo *files = storage_list_photos(&count);

    printf("Content-Type: text/html\r\n");
    if (g_config.enable_cors) {
        printf("Access-Control-Allow-Origin: *\r\n");
    }
    printf("\r\n");

    printf("<!DOCTYPE html>\n");
    printf("<html>\n");
    printf("<head>\n");
    printf("<title>Photo Booth</title>\n");
    printf("<style>\n");
    printf("body { font-family: Arial, sans-serif; max-width: 1200px; margin: 0 auto; padding: 20px; }\n");
    printf("h1 { color: #333; }\n");
    printf(".photo-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 20px; }\n");
    printf(".photo-card { border: 1px solid #ddd; border-radius: 8px; padding: 15px; }\n");
    printf(".photo-card img { max-width: 100%%; height: auto; border-radius: 4px; }\n");
    printf(".photo-card a { color: #0066cc; text-decoration: none; }\n");
    printf(".photo-card a:hover { text-decoration: underline; }\n");
    printf("</style>\n");
    printf("</head>\n");
    printf("<body>\n");
    printf("<h1>Photo Booth</h1>\n");
    printf("<p>Total photos: %d</p>\n", count);
    printf("<div class=\"photo-grid\">\n");

    for (int i = 0; i < count; i++) {
        printf("<div class=\"photo-card\">\n");
        printf("  <h3>%s</h3>\n", files[i].filename);
        printf("  <a href=\"/local/photo_booth/photo.cgi?file=%s\" target=\"_blank\">\n", files[i].filename);
        printf("    <img src=\"/local/photo_booth/photo.cgi?file=%s\" alt=\"Photo\" />\n", files[i].filename);
        printf("  </a>\n");
        printf("  <p><a href=\"/local/photo_booth/qr.cgi?file=%s\" target=\"_blank\">View QR Code</a></p>\n", files[i].filename);
        printf("</div>\n");
    }

    printf("</div>\n");
    printf("</body>\n");
    printf("</html>\n");

    free(files);
}

// Handle photo.cgi - serve JPEG image
static void handle_photo(const char *filename) {
    if (!filename || strlen(filename) == 0) {
        printf("Status: 400 Bad Request\r\n");
        printf("Content-Type: text/plain\r\n\r\n");
        printf("Missing file parameter\n");
        return;
    }

    char decoded_filename[512];
    url_decode(decoded_filename, filename);

    char filepath[512];
    snprintf(filepath, sizeof(filepath), "/tmp/photo_booth/%s", decoded_filename);

    FILE *file = fopen(filepath, "rb");
    if (!file) {
        printf("Status: 404 Not Found\r\n");
        printf("Content-Type: text/plain\r\n\r\n");
        printf("Photo not found\n");
        return;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    printf("Content-Type: image/jpeg\r\n");
    printf("Content-Length: %ld\r\n", file_size);
    if (g_config.enable_cors) {
        printf("Access-Control-Allow-Origin: *\r\n");
    }
    printf("\r\n");

    char buffer[4096];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        fwrite(buffer, 1, bytes_read, stdout);
    }

    fclose(file);
}

// Handle qr.cgi - generate and serve QR code SVG
static void handle_qr(const char *filename) {
    if (!filename || strlen(filename) == 0) {
        printf("Status: 400 Bad Request\r\n");
        printf("Content-Type: text/plain\r\n\r\n");
        printf("Missing file parameter\n");
        return;
    }

    char decoded_filename[512];
    url_decode(decoded_filename, filename);

    // Build photo URL
    char photo_url[256];
    snprintf(photo_url, sizeof(photo_url), "/local/photo_booth/photo.cgi?file=%s", decoded_filename);

    // Generate QR code
    QRCode qr = qr_generator_create(photo_url, 4);
    if (!qr.data) {
        printf("Status: 500 Internal Server Error\r\n");
        printf("Content-Type: text/plain\r\n\r\n");
        printf("Failed to generate QR code\n");
        return;
    }

    printf("Content-Type: image/svg+xml\r\n");
    printf("Content-Length: %zu\r\n", qr.size);
    if (g_config.enable_cors) {
        printf("Access-Control-Allow-Origin: *\r\n");
    }
    printf("\r\n");

    fwrite(qr.data, 1, qr.size, stdout);

    qr_generator_free(&qr);
}

// Handle capture.cgi - capture photo from camera
static void handle_capture(void) {
    if (!g_components_ready) {
        printf("Status: 503 Service Unavailable\r\n");
        printf("Content-Type: application/json\r\n\r\n");
        printf("{\"success\": false, \"error\": \"Components not ready\"}\n");
        return;
    }

    // Capture image
    size_t jpeg_size = 0;
    void *jpeg_data = image_handler_capture_jpeg(&jpeg_size);

    if (!jpeg_data || jpeg_size == 0) {
        printf("Status: 500 Internal Server Error\r\n");
        printf("Content-Type: application/json\r\n\r\n");
        printf("{\"success\": false, \"error\": \"Failed to capture image\"}\n");
        return;
    }

    // Save photo
    char *filepath = storage_save_photo(jpeg_data, jpeg_size);
    free(jpeg_data);

    if (!filepath) {
        printf("Status: 507 Insufficient Storage\r\n");
        printf("Content-Type: application/json\r\n\r\n");
        printf("{\"success\": false, \"error\": \"Failed to save photo\"}\n");
        return;
    }

    // Extract filename from path
    char *filename = strrchr(filepath, '/');
    if (filename) {
        filename++; // Skip the '/'
    } else {
        filename = filepath;
    }

    // Build URLs
    char photo_url[256];
    char qr_url[256];
    snprintf(photo_url, sizeof(photo_url), "/local/photo_booth/photo.cgi?file=%s", filename);
    snprintf(qr_url, sizeof(qr_url), "/local/photo_booth/qr.cgi?file=%s", filename);

    // Send JSON response
    printf("Content-Type: application/json\r\n");
    if (g_config.enable_cors) {
        printf("Access-Control-Allow-Origin: *\r\n");
    }
    printf("\r\n");
    printf("{\"success\": true, \"filename\": \"%s\", \"photo_url\": \"%s\", \"qr_url\": \"%s\", \"size_bytes\": %zu}\n",
           filename, photo_url, qr_url, jpeg_size);

    free(filepath);
}

// Main FastCGI request loop
static void* fastcgi_loop(void *arg) {
    (void)arg;

    fprintf(stderr, "FastCGI: Entering request loop\n");
    fflush(stderr);

    while (FCGI_Accept() >= 0) {
        char *script_name = getenv("SCRIPT_NAME");
        char *query_string = getenv("QUERY_STRING");
        char *request_uri = getenv("REQUEST_URI");

        // LOG REQUEST DETAILS
        fprintf(stderr, "FastCGI: Request received - SCRIPT_NAME='%s', REQUEST_URI='%s'\n",
                script_name ? script_name : "(null)",
                request_uri ? request_uri : "(null)");
        fflush(stderr);

        // Route based on script name
        if (script_name && strstr(script_name, "index.cgi")) {
            handle_index();
        } else if (script_name && strstr(script_name, "photo.cgi")) {
            char *filename = get_query_param(query_string, "file");
            handle_photo(filename ? filename : "");
            free(filename);
        } else if (script_name && strstr(script_name, "qr.cgi")) {
            char *filename = get_query_param(query_string, "file");
            handle_qr(filename ? filename : "");
            free(filename);
        } else if (script_name && strstr(script_name, "capture.cgi")) {
            handle_capture();
        } else {
            fprintf(stderr, "FastCGI: WARNING - Unknown endpoint, returning 404\n");
            fflush(stderr);
            printf("Status: 404 Not Found\r\n");
            printf("Content-Type: text/plain\r\n\r\n");
            printf("Unknown endpoint\n");
        }

        FCGI_Finish();
    }

    fprintf(stderr, "FastCGI: Loop exited - FCGI_Accept() returned -1\n");
    fflush(stderr);
    return NULL;
}

// Initialize web server
int webserver_init(const WebServerConfig *config, bool components_ready) {
    if (g_initialized) {
        fprintf(stderr, "Web server already initialized\n");
        return -1;
    }

    if (!config) {
        fprintf(stderr, "NULL config provided\n");
        return -1;
    }

    g_config = *config;
    g_components_ready = components_ready;
    g_initialized = true;

    printf("FastCGI web server initialized (CORS %s)\n",
           g_config.enable_cors ? "enabled" : "disabled");

    return 0;
}

// Start web server
int webserver_start(void) {
    if (!g_initialized) {
        fprintf(stderr, "Web server not initialized\n");
        return -1;
    }

    if (g_running) {
        fprintf(stderr, "Web server already running\n");
        return -1;
    }

    g_running = true;

    // FastCGI server runs in foreground
    // The FastCGI library handles the socket setup
    printf("FastCGI web server started\n");
    printf("Endpoints available at:\n");
    printf("  /local/photo_booth/index.cgi\n");
    printf("  /local/photo_booth/photo.cgi?file=<filename>\n");
    printf("  /local/photo_booth/qr.cgi?file=<filename>\n");
    printf("  /local/photo_booth/capture.cgi\n");
    fflush(stdout);  // Force output before blocking call

    // Run FastCGI loop
    fastcgi_loop(NULL);

    return 0;
}

// Stop web server
void webserver_stop(void) {
    if (!g_running) {
        return;
    }

    g_running = false;
    printf("FastCGI web server stopped\n");
}

// Shutdown web server
void webserver_shutdown(void) {
    webserver_stop();

    if (g_initialized) {
        printf("FastCGI web server shutdown\n");
        g_initialized = false;
    }
}

// Check if running
bool webserver_is_running(void) {
    return g_running;
}
