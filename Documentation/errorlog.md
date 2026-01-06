2026-01-06T14:41:55.345+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Config error: unable to open ./config.json: No such file or directory (line -1)
2026-01-06T14:41:55.345+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Warning: Could not load config.json, using defaults
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: === Photo Booth ACAP Starting ===
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: === Photo Booth Configuration ===
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Gesture Detection:
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   enabled: true
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   confidence_threshold: 0.75
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   debounce_seconds: 5
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   detection_fps: 10
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: People Detection:
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   enabled: true
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   auto_crop: true
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   min_crop_width: 1280
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   min_crop_height: 720
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   padding_percent: 10
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   max_people_count: 10
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Storage:
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   max_storage_mb: 100
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   expiry_minutes: 10
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   cleanup_interval_seconds: 60
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   delete_after_download: false
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Web Server:
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   port: 8080
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   enable_cors: true
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Camera:
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   resolution: 3840x2160
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]:   framerate: 10 fps
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: ================================
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Storage initialized: /tmp/photo_booth (max: 100 MB, expiry: 10 min)
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Storage initialized at /tmp/photo_booth
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Image handler initialized: 3840x2160 @ 10 fps (JPEG)
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Camera initialized (3840x2160 @ 10fps)
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: QR generator initialized (custom implementation)
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: QR generator initialized
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: === Photo Booth ACAP Ready ===
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Access gallery at: http://<camera-ip>/local/photo_booth/index.cgi
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Capture photo at: http://<camera-ip>/local/photo_booth/capture.cgi
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Status: 404 Not Found
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Content-Type: text/plain
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: 
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Unknown endpoint
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: === Photo Booth ACAP Shutting Down ===
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: FastCGI web server stopped
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: FastCGI web server shutdown
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: QR generator shutdown
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Image handler shutdown
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Storage shutdown
2026-01-06T14:41:55.442+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4965]: Shutdown complete
2026-01-06T14:41:55.664+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Config error: unable to open ./config.json: No such file or directory (line -1)
2026-01-06T14:41:55.664+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Warning: Could not load config.json, using defaults
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: === Photo Booth ACAP Starting ===
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: === Photo Booth Configuration ===
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Gesture Detection:
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   enabled: true
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   confidence_threshold: 0.75
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   debounce_seconds: 5
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   detection_fps: 10
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: People Detection:
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   enabled: true
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   auto_crop: true
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   min_crop_width: 1280
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   min_crop_height: 720
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   padding_percent: 10
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   max_people_count: 10
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Storage:
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   max_storage_mb: 100
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   expiry_minutes: 10
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   cleanup_interval_seconds: 60
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   delete_after_download: false
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Web Server:
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   port: 8080
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   enable_cors: true
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Camera:
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   resolution: 3840x2160
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]:   framerate: 10 fps
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: ================================
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Storage initialized: /tmp/photo_booth (max: 100 MB, expiry: 10 min)
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Storage initialized at /tmp/photo_booth
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Image handler initialized: 3840x2160 @ 10 fps (JPEG)
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Camera initialized (3840x2160 @ 10fps)
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: QR generator initialized (custom implementation)
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: QR generator initialized
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: === Photo Booth ACAP Ready ===
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Access gallery at: http://<camera-ip>/local/photo_booth/index.cgi
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Capture photo at: http://<camera-ip>/local/photo_booth/capture.cgi
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Status: 404 Not Found
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Content-Type: text/plain
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: 
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Unknown endpoint
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: === Photo Booth ACAP Shutting Down ===
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: FastCGI web server stopped
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: FastCGI web server shutdown
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: QR generator shutdown
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Image handler shutdown
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Storage shutdown
2026-01-06T14:41:55.685+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4969]: Shutdown complete
2026-01-06T14:41:55.916+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Config error: unable to open ./config.json: No such file or directory (line -1)
2026-01-06T14:41:55.916+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Warning: Could not load config.json, using defaults
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: === Photo Booth ACAP Starting ===
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: === Photo Booth Configuration ===
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Gesture Detection:
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   enabled: true
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   confidence_threshold: 0.75
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   debounce_seconds: 5
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   detection_fps: 10
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: People Detection:
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   enabled: true
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   auto_crop: true
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   min_crop_width: 1280
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   min_crop_height: 720
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   padding_percent: 10
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   max_people_count: 10
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Storage:
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   max_storage_mb: 100
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   expiry_minutes: 10
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   cleanup_interval_seconds: 60
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   delete_after_download: false
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Web Server:
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   port: 8080
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   enable_cors: true
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Camera:
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   resolution: 3840x2160
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]:   framerate: 10 fps
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: ================================
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Storage initialized: /tmp/photo_booth (max: 100 MB, expiry: 10 min)
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Storage initialized at /tmp/photo_booth
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Image handler initialized: 3840x2160 @ 10 fps (JPEG)
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Camera initialized (3840x2160 @ 10fps)
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: QR generator initialized (custom implementation)
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: QR generator initialized
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: === Photo Booth ACAP Ready ===
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Access gallery at: http://<camera-ip>/local/photo_booth/index.cgi
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Capture photo at: http://<camera-ip>/local/photo_booth/capture.cgi
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Status: 404 Not Found
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Content-Type: text/plain
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: 
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Unknown endpoint
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: === Photo Booth ACAP Shutting Down ===
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: FastCGI web server stopped
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: FastCGI web server shutdown
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: QR generator shutdown
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Image handler shutdown
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Storage shutdown
2026-01-06T14:41:55.936+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4971]: Shutdown complete
2026-01-06T14:41:56.164+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Config error: unable to open ./config.json: No such file or directory (line -1)
2026-01-06T14:41:56.164+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Warning: Could not load config.json, using defaults
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: === Photo Booth ACAP Starting ===
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: === Photo Booth Configuration ===
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Gesture Detection:
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   enabled: true
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   confidence_threshold: 0.75
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   debounce_seconds: 5
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   detection_fps: 10
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: People Detection:
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   enabled: true
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   auto_crop: true
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   min_crop_width: 1280
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   min_crop_height: 720
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   padding_percent: 10
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   max_people_count: 10
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Storage:
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   max_storage_mb: 100
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   expiry_minutes: 10
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   cleanup_interval_seconds: 60
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   delete_after_download: false
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Web Server:
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   port: 8080
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   enable_cors: true
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Camera:
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   resolution: 3840x2160
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]:   framerate: 10 fps
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: ================================
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Storage initialized: /tmp/photo_booth (max: 100 MB, expiry: 10 min)
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Storage initialized at /tmp/photo_booth
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Image handler initialized: 3840x2160 @ 10 fps (JPEG)
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Camera initialized (3840x2160 @ 10fps)
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: QR generator initialized (custom implementation)
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: QR generator initialized
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: === Photo Booth ACAP Ready ===
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Access gallery at: http://<camera-ip>/local/photo_booth/index.cgi
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Capture photo at: http://<camera-ip>/local/photo_booth/capture.cgi
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Status: 404 Not Found
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Content-Type: text/plain
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: 
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Unknown endpoint
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: === Photo Booth ACAP Shutting Down ===
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: FastCGI web server stopped
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: FastCGI web server shutdown
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: QR generator shutdown
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Image handler shutdown
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Storage shutdown
2026-01-06T14:41:56.185+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4973]: Shutdown complete
2026-01-06T14:41:56.414+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Config error: unable to open ./config.json: No such file or directory (line -1)
2026-01-06T14:41:56.414+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Warning: Could not load config.json, using defaults
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: === Photo Booth ACAP Starting ===
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: === Photo Booth Configuration ===
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Gesture Detection:
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   enabled: true
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   confidence_threshold: 0.75
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   debounce_seconds: 5
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   detection_fps: 10
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: People Detection:
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   enabled: true
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   auto_crop: true
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   min_crop_width: 1280
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   min_crop_height: 720
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   padding_percent: 10
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   max_people_count: 10
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Storage:
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   max_storage_mb: 100
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   expiry_minutes: 10
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   cleanup_interval_seconds: 60
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   delete_after_download: false
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Web Server:
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   port: 8080
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   enable_cors: true
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Camera:
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   resolution: 3840x2160
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]:   framerate: 10 fps
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: ================================
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Storage initialized: /tmp/photo_booth (max: 100 MB, expiry: 10 min)
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Storage initialized at /tmp/photo_booth
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Image handler initialized: 3840x2160 @ 10 fps (JPEG)
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Camera initialized (3840x2160 @ 10fps)
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: QR generator initialized (custom implementation)
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: QR generator initialized
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: === Photo Booth ACAP Ready ===
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Access gallery at: http://<camera-ip>/local/photo_booth/index.cgi
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Capture photo at: http://<camera-ip>/local/photo_booth/capture.cgi
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Status: 404 Not Found
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Content-Type: text/plain
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: 
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Unknown endpoint
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: === Photo Booth ACAP Shutting Down ===
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: FastCGI web server stopped
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: FastCGI web server shutdown
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: QR generator shutdown
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Image handler shutdown
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Storage shutdown
2026-01-06T14:41:56.434+01:00 axis-b8a44ff11198 [ INFO    ] photo_booth[4975]: Shutdown complete
