#include "webserver.h"
#include "storage_manager.h"
#include "image_handler.h"
#include "qr_generator.h"
#include "fcgiapp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>

static WebServerConfig g_config;
static bool g_initialized = false;
static bool g_running = false;
static bool g_components_ready = false;
static FCGX_Request g_fcgi_request;
static int g_fcgi_socket = -1;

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
static void handle_index_fcgx(FCGX_Request *request) {
    int count;
    FileInfo *files = storage_list_photos(&count);

    FCGX_FPrintF(request->out, "Content-Type: text/html\r\n");
    if (g_config.enable_cors) {
        FCGX_FPrintF(request->out, "Access-Control-Allow-Origin: *\r\n");
    }
    FCGX_FPrintF(request->out, "\r\n");

    FCGX_FPrintF(request->out, "<!DOCTYPE html>\n");
    FCGX_FPrintF(request->out, "<html>\n");
    FCGX_FPrintF(request->out, "<head>\n");
    FCGX_FPrintF(request->out, "<title>Photo Booth</title>\n");
    FCGX_FPrintF(request->out, "<style>\n");
    FCGX_FPrintF(request->out, "body { font-family: Arial, sans-serif; max-width: 1200px; margin: 0 auto; padding: 20px; }\n");
    FCGX_FPrintF(request->out, "h1 { color: #333; }\n");
    FCGX_FPrintF(request->out, ".photo-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 20px; }\n");
    FCGX_FPrintF(request->out, ".photo-card { border: 1px solid #ddd; border-radius: 8px; padding: 15px; }\n");
    FCGX_FPrintF(request->out, ".photo-card img { max-width: 100%%; height: auto; border-radius: 4px; }\n");
    FCGX_FPrintF(request->out, ".photo-card a { color: #0066cc; text-decoration: none; }\n");
    FCGX_FPrintF(request->out, ".photo-card a:hover { text-decoration: underline; }\n");
    FCGX_FPrintF(request->out, ".capture-section { margin: 20px 0; text-align: center; }\n");
    FCGX_FPrintF(request->out, ".capture-btn { background: #0066cc; color: white; border: none; padding: 15px 30px; font-size: 18px; border-radius: 8px; cursor: pointer; }\n");
    FCGX_FPrintF(request->out, ".capture-btn:hover { background: #0052a3; }\n");
    FCGX_FPrintF(request->out, ".capture-btn:disabled { background: #ccc; cursor: not-allowed; }\n");
    FCGX_FPrintF(request->out, ".status-message { margin: 10px 0; padding: 10px; border-radius: 4px; }\n");
    FCGX_FPrintF(request->out, ".status-success { background: #d4edda; color: #155724; }\n");
    FCGX_FPrintF(request->out, ".status-error { background: #f8d7da; color: #721c24; }\n");
    FCGX_FPrintF(request->out, ".status-loading { background: #cce5ff; color: #004085; }\n");
    FCGX_FPrintF(request->out, "</style>\n");
    FCGX_FPrintF(request->out, "</head>\n");
    FCGX_FPrintF(request->out, "<body>\n");
    FCGX_FPrintF(request->out, "<script>\n");
    FCGX_FPrintF(request->out, "function capturePhoto() {\n");
    FCGX_FPrintF(request->out, "  const btn = document.getElementById('captureBtn');\n");
    FCGX_FPrintF(request->out, "  const status = document.getElementById('captureStatus');\n");
    FCGX_FPrintF(request->out, "  btn.disabled = true; btn.textContent = 'Capturing...';\n");
    FCGX_FPrintF(request->out, "  status.className = 'status-message status-loading';\n");
    FCGX_FPrintF(request->out, "  status.textContent = 'Taking photo, please wait...';\n");
    FCGX_FPrintF(request->out, "  status.style.display = 'block';\n");
    FCGX_FPrintF(request->out, "  fetch('/local/photo_booth/capture.cgi', { method: 'POST' })\n");
    FCGX_FPrintF(request->out, "    .then(r => r.json())\n");
    FCGX_FPrintF(request->out, "    .then(d => {\n");
    FCGX_FPrintF(request->out, "      if (d.success) {\n");
    FCGX_FPrintF(request->out, "        status.className = 'status-message status-success';\n");
    FCGX_FPrintF(request->out, "        status.textContent = 'Photo captured! Reloading...';\n");
    FCGX_FPrintF(request->out, "        setTimeout(() => window.location.reload(), 1000);\n");
    FCGX_FPrintF(request->out, "      } else {\n");
    FCGX_FPrintF(request->out, "        status.className = 'status-message status-error';\n");
    FCGX_FPrintF(request->out, "        status.textContent = 'Error: ' + (d.error || 'Unknown');\n");
    FCGX_FPrintF(request->out, "        btn.disabled = false; btn.textContent = 'Capture Photo';\n");
    FCGX_FPrintF(request->out, "      }\n");
    FCGX_FPrintF(request->out, "    })\n");
    FCGX_FPrintF(request->out, "    .catch(e => {\n");
    FCGX_FPrintF(request->out, "      status.className = 'status-message status-error';\n");
    FCGX_FPrintF(request->out, "      status.textContent = 'Network error: ' + e.message;\n");
    FCGX_FPrintF(request->out, "      btn.disabled = false; btn.textContent = 'Capture Photo';\n");
    FCGX_FPrintF(request->out, "    });\n");
    FCGX_FPrintF(request->out, "}\n");
    FCGX_FPrintF(request->out, "</script>\n");
    FCGX_FPrintF(request->out, "<h1>Photo Booth</h1>\n");
    FCGX_FPrintF(request->out, "<div class=\"capture-section\">\n");
    FCGX_FPrintF(request->out, "  <button id=\"captureBtn\" class=\"capture-btn\" onclick=\"capturePhoto()\">Capture Photo</button>\n");
    FCGX_FPrintF(request->out, "  <div id=\"captureStatus\" class=\"status-message\" style=\"display:none;\"></div>\n");
    FCGX_FPrintF(request->out, "</div>\n");
    FCGX_FPrintF(request->out, "<p>Total photos: %d</p>\n", count);
    FCGX_FPrintF(request->out, "<div class=\"photo-grid\">\n");

    for (int i = 0; i < count; i++) {
        FCGX_FPrintF(request->out, "<div class=\"photo-card\">\n");
        FCGX_FPrintF(request->out, "  <h3>%s</h3>\n", files[i].filename);
        FCGX_FPrintF(request->out, "  <a href=\"/local/photo_booth/photo.cgi?file=%s\" target=\"_blank\">\n", files[i].filename);
        FCGX_FPrintF(request->out, "    <img src=\"/local/photo_booth/photo.cgi?file=%s\" alt=\"Photo\" />\n", files[i].filename);
        FCGX_FPrintF(request->out, "  </a>\n");
        FCGX_FPrintF(request->out, "  <p><a href=\"/local/photo_booth/photo.cgi?file=%s\" download=\"%s\" style=\"color: #0066cc; text-decoration: none; font-weight: bold;\">Download</a></p>\n", files[i].filename, files[i].filename);
        FCGX_FPrintF(request->out, "</div>\n");
    }

    FCGX_FPrintF(request->out, "</div>\n");
    FCGX_FPrintF(request->out, "</body>\n");
    FCGX_FPrintF(request->out, "</html>\n");

    free(files);
}

// Handle photo.cgi - serve JPEG image
static void handle_photo_fcgx(FCGX_Request *request, const char *filename) {
    if (!filename || strlen(filename) == 0) {
        FCGX_FPrintF(request->out, "Status: 400 Bad Request\r\n");
        FCGX_FPrintF(request->out, "Content-Type: text/plain\r\n\r\n");
        FCGX_FPrintF(request->out, "Missing file parameter\n");
        return;
    }

    char decoded_filename[512];
    url_decode(decoded_filename, filename);

    char filepath[512];
    snprintf(filepath, sizeof(filepath), "/tmp/photo_booth/%s", decoded_filename);

    FILE *file = fopen(filepath, "rb");
    if (!file) {
        FCGX_FPrintF(request->out, "Status: 404 Not Found\r\n");
        FCGX_FPrintF(request->out, "Content-Type: text/plain\r\n\r\n");
        FCGX_FPrintF(request->out, "Photo not found\n");
        return;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    FCGX_FPrintF(request->out, "Content-Type: image/jpeg\r\n");
    FCGX_FPrintF(request->out, "Content-Length: %ld\r\n", file_size);
    if (g_config.enable_cors) {
        FCGX_FPrintF(request->out, "Access-Control-Allow-Origin: *\r\n");
    }
    FCGX_FPrintF(request->out, "\r\n");

    char buffer[4096];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        FCGX_PutStr(buffer, bytes_read, request->out);
    }

    fclose(file);
}

// Handle qr.cgi - generate and serve QR code SVG
static void handle_qr_fcgx(FCGX_Request *request, const char *filename) {
    if (!filename || strlen(filename) == 0) {
        FCGX_FPrintF(request->out, "Status: 400 Bad Request\r\n");
        FCGX_FPrintF(request->out, "Content-Type: text/plain\r\n\r\n");
        FCGX_FPrintF(request->out, "Missing file parameter\n");
        return;
    }

    char decoded_filename[512];
    url_decode(decoded_filename, filename);

    // Get HTTP host from request
    char *http_host = FCGX_GetParam("HTTP_HOST", request->envp);
    if (!http_host) {
        http_host = "camera";  // Fallback
    }

    // Build absolute photo URL (required for iPhone QR scanning)
    // Use short parameter name to fit Version 4 QR limit (77 chars)
    char photo_url[512];
    snprintf(photo_url, sizeof(photo_url), "http://%s/local/photo_booth/photo.cgi?f=%s",
             http_host, decoded_filename);

    // Generate QR code
    QRCode qr = qr_generator_create(photo_url, 4);
    if (!qr.data) {
        FCGX_FPrintF(request->out, "Status: 500 Internal Server Error\r\n");
        FCGX_FPrintF(request->out, "Content-Type: text/plain\r\n\r\n");
        FCGX_FPrintF(request->out, "Failed to generate QR code\n");
        return;
    }

    FCGX_FPrintF(request->out, "Content-Type: image/svg+xml\r\n");
    FCGX_FPrintF(request->out, "Content-Length: %zu\r\n", qr.size);
    if (g_config.enable_cors) {
        FCGX_FPrintF(request->out, "Access-Control-Allow-Origin: *\r\n");
    }
    FCGX_FPrintF(request->out, "\r\n");

    FCGX_PutStr(qr.data, qr.size, request->out);

    qr_generator_free(&qr);
}

// Handle capture.cgi - capture photo from camera
static void handle_capture_fcgx(FCGX_Request *request) {
    if (!g_components_ready) {
        FCGX_FPrintF(request->out, "Status: 503 Service Unavailable\r\n");
        FCGX_FPrintF(request->out, "Content-Type: application/json\r\n\r\n");
        FCGX_FPrintF(request->out, "{\"success\": false, \"error\": \"Components not ready\"}\n");
        return;
    }

    // Capture image
    size_t jpeg_size = 0;
    void *jpeg_data = image_handler_capture_jpeg(&jpeg_size);

    if (!jpeg_data || jpeg_size == 0) {
        FCGX_FPrintF(request->out, "Status: 500 Internal Server Error\r\n");
        FCGX_FPrintF(request->out, "Content-Type: application/json\r\n\r\n");
        FCGX_FPrintF(request->out, "{\"success\": false, \"error\": \"Failed to capture image\"}\n");
        return;
    }

    // Save photo
    char *filepath = storage_save_photo(jpeg_data, jpeg_size);
    free(jpeg_data);

    if (!filepath) {
        FCGX_FPrintF(request->out, "Status: 507 Insufficient Storage\r\n");
        FCGX_FPrintF(request->out, "Content-Type: application/json\r\n\r\n");
        FCGX_FPrintF(request->out, "{\"success\": false, \"error\": \"Failed to save photo\"}\n");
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

    // Build JSON response
    char json_response[512];
    int json_len = snprintf(json_response, sizeof(json_response),
        "{\"success\": true, \"filename\": \"%s\", \"photo_url\": \"%s\", \"qr_url\": \"%s\", \"size_bytes\": %zu}",
        filename, photo_url, qr_url, jpeg_size);

    // Send JSON response with Content-Length
    FCGX_FPrintF(request->out, "Content-Type: application/json\r\n");
    FCGX_FPrintF(request->out, "Content-Length: %d\r\n", json_len);
    if (g_config.enable_cors) {
        FCGX_FPrintF(request->out, "Access-Control-Allow-Origin: *\r\n");
    }
    FCGX_FPrintF(request->out, "\r\n");
    FCGX_FPrintF(request->out, "%s", json_response);

    free(filepath);
}

// Main FastCGI request loop
static void* fastcgi_loop(void *arg) {
    (void)arg;

    // Get socket path from ACAP environment
    const char *socket_path = getenv("FCGI_SOCKET_NAME");
    if (!socket_path) {
        fprintf(stderr, "FastCGI: ERROR - FCGI_SOCKET_NAME environment variable not set\n");
        fflush(stderr);
        return NULL;
    }

    fprintf(stderr, "FastCGI: Using socket: %s\n", socket_path);
    fflush(stderr);

    // Initialize FastCGI library
    int init_result = FCGX_Init();
    if (init_result != 0) {
        fprintf(stderr, "FastCGI: ERROR - FCGX_Init() failed with code %d\n", init_result);
        fflush(stderr);
        return NULL;
    }

    fprintf(stderr, "FastCGI: Library initialized\n");
    fflush(stderr);

    // Open socket
    g_fcgi_socket = FCGX_OpenSocket(socket_path, 5);
    if (g_fcgi_socket < 0) {
        fprintf(stderr, "FastCGI: ERROR - Failed to open socket: %s\n", socket_path);
        fflush(stderr);
        return NULL;
    }

    fprintf(stderr, "FastCGI: Socket opened (fd: %d)\n", g_fcgi_socket);
    fflush(stderr);

    // Set socket permissions so web server can connect
    if (chmod(socket_path, S_IRWXU | S_IRWXG | S_IRWXO) != 0) {
        fprintf(stderr, "FastCGI: WARNING - Failed to set socket permissions: %s\n", socket_path);
        fflush(stderr);
    } else {
        fprintf(stderr, "FastCGI: Socket permissions set\n");
        fflush(stderr);
    }

    // Initialize request structure
    int req_init = FCGX_InitRequest(&g_fcgi_request, g_fcgi_socket, 0);
    if (req_init != 0) {
        fprintf(stderr, "FastCGI: ERROR - FCGX_InitRequest() failed with code %d\n", req_init);
        fflush(stderr);
        return NULL;
    }

    fprintf(stderr, "FastCGI: Request structure initialized\n");
    fprintf(stderr, "FastCGI: Entering request loop\n");
    fflush(stderr);

    // Accept requests
    while (FCGX_Accept_r(&g_fcgi_request) == 0) {
        char *script_name = FCGX_GetParam("SCRIPT_NAME", g_fcgi_request.envp);
        char *query_string = FCGX_GetParam("QUERY_STRING", g_fcgi_request.envp);
        char *request_uri = FCGX_GetParam("REQUEST_URI", g_fcgi_request.envp);

        // LOG REQUEST DETAILS
        fprintf(stderr, "FastCGI: Request - SCRIPT_NAME='%s', REQUEST_URI='%s'\n",
                script_name ? script_name : "(null)",
                request_uri ? request_uri : "(null)");
        fflush(stderr);

        // Route based on script name
        if (script_name == NULL || strlen(script_name) == 0) {
            // Health check or initialization request
            fprintf(stderr, "FastCGI: Health check request (null SCRIPT_NAME)\n");
            fflush(stderr);
            FCGX_FPrintF(g_fcgi_request.out, "Status: 200 OK\r\n");
            FCGX_FPrintF(g_fcgi_request.out, "Content-Type: text/plain\r\n\r\n");
            FCGX_FPrintF(g_fcgi_request.out, "Photo Booth ACAP - Running\n");
        } else if (strstr(script_name, "index.cgi")) {
            handle_index_fcgx(&g_fcgi_request);
        } else if (strstr(script_name, "photo.cgi")) {
            // Try short param first (QR codes), then long param (gallery links)
            char *filename = get_query_param(query_string, "f");
            if (!filename) {
                filename = get_query_param(query_string, "file");
            }
            handle_photo_fcgx(&g_fcgi_request, filename ? filename : "");
            free(filename);
        } else if (strstr(script_name, "qr.cgi")) {
            // Try short param first, then long param
            char *filename = get_query_param(query_string, "f");
            if (!filename) {
                filename = get_query_param(query_string, "file");
            }
            handle_qr_fcgx(&g_fcgi_request, filename ? filename : "");
            free(filename);
        } else if (strstr(script_name, "capture.cgi")) {
            handle_capture_fcgx(&g_fcgi_request);
        } else {
            fprintf(stderr, "FastCGI: WARNING - Unknown endpoint '%s'\n", script_name);
            fflush(stderr);
            FCGX_FPrintF(g_fcgi_request.out, "Status: 404 Not Found\r\n");
            FCGX_FPrintF(g_fcgi_request.out, "Content-Type: text/plain\r\n\r\n");
            FCGX_FPrintF(g_fcgi_request.out, "Unknown endpoint\n");
        }

        FCGX_Finish_r(&g_fcgi_request);
    }

    fprintf(stderr, "FastCGI: Loop exited\n");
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

    // Clean up FastCGI resources
    if (g_fcgi_socket >= 0) {
        close(g_fcgi_socket);
        g_fcgi_socket = -1;
    }

    if (g_initialized) {
        printf("FastCGI web server shutdown\n");
        g_initialized = false;
    }
}

// Check if running
bool webserver_is_running(void) {
    return g_running;
}
