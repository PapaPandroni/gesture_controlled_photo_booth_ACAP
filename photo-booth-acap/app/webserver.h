#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "config.h"
#include <stddef.h>
#include <stdbool.h>

// Initialize web server with configuration
// components_ready: signals whether image capture components are initialized
// Returns 0 on success, -1 on error
int webserver_init(const WebServerConfig *config, bool components_ready);

// Start the web server (blocking or threaded)
// Returns 0 on success, -1 on error
int webserver_start(void);

// Stop the web server
void webserver_stop(void);

// Shutdown and cleanup web server
void webserver_shutdown(void);

// Check if web server is running
bool webserver_is_running(void);

#endif
