PROG = $(shell jq -r '.acapPackageConf.setup.appName' manifest.json)
SRCS = main.c \
       webserver.c \
       image_handler.c \
       gesture_detector.c \
       people_counter.c \
       qr_generator.c \
       storage_manager.c \
       config.c \
       utils.c

OBJS = $(SRCS:.c=.o)
DEBUG_DIR = debug

# AXIS SDK packages
PKGS = gio-2.0 vdostream

# Libraries (will be added as needed in later phases)
LDLIBS += -ljansson          # Phase 2: Configuration system
# LDLIBS += -lmicrohttpd  # Phase 7: Web server
# LDLIBS += -lqrencode     # Phase 6: QR generation
# LDLIBS += -ljpeg -lpng   # Phase 4/5: Image handling
LDLIBS += -lpthread -lm
LDLIBS += $(shell PKG_CONFIG_PATH=$(PKG_CONFIG_PATH) pkg-config --libs $(PKGS))

# Compiler flags
CFLAGS += -Wall -Wextra -O2
CFLAGS += $(shell PKG_CONFIG_PATH=$(PKG_CONFIG_PATH) pkg-config --cflags $(PKGS))

# Optional TensorFlow Lite
ifdef USE_TFLITE
LDLIBS += -ltensorflowlite_c
CFLAGS += -DUSE_TFLITE
endif

all: $(PROG)

$(PROG): $(OBJS)
	install -d $(DEBUG_DIR)
	$(CC) $^ $(CFLAGS) $(LIBS) $(LDFLAGS) $(LDLIBS) -o $(DEBUG_DIR)/$@
	cp $(DEBUG_DIR)/$@ .
	$(STRIP) $@

clean:
	rm -rf $(PROG) $(OBJS) *.eap* *_LICENSE.txt package.conf* param.conf tmp* $(DEBUG_DIR)
