/**
 * Simplified MQTT Client for Photo Booth ACAP
 * Minimal implementation without ACAP framework dependencies
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <unistd.h>
#include "mqtt_client.h"
#include "MQTTAsync.h"

// Function pointers for dynamically loaded Paho MQTT library
typedef int (*MQTTAsync_create_func)(MQTTAsync*, const char*, const char*, int, void*);
typedef int (*MQTTAsync_connect_func)(MQTTAsync, const MQTTAsync_connectOptions*);
typedef int (*MQTTAsync_disconnect_func)(MQTTAsync, const MQTTAsync_disconnectOptions*);
typedef int (*MQTTAsync_subscribe_func)(MQTTAsync, const char*, int, MQTTAsync_responseOptions*);
typedef int (*MQTTAsync_unsubscribe_func)(MQTTAsync, const char*, MQTTAsync_responseOptions*);
typedef int (*MQTTAsync_setCallbacks_func)(MQTTAsync, void*, MQTTAsync_connectionLost*, MQTTAsync_messageArrived*, MQTTAsync_deliveryComplete*);
typedef void (*MQTTAsync_freeMessage_func)(MQTTAsync_message**);
typedef void (*MQTTAsync_free_func)(void*);
typedef void (*MQTTAsync_destroy_func)(MQTTAsync*);

static struct {
    MQTTAsync_create_func create;
    MQTTAsync_connect_func connect;
    MQTTAsync_disconnect_func disconnect;
    MQTTAsync_subscribe_func subscribe;
    MQTTAsync_unsubscribe_func unsubscribe;
    MQTTAsync_setCallbacks_func setCallbacks;
    MQTTAsync_freeMessage_func freeMessage;
    MQTTAsync_free_func free;
    MQTTAsync_destroy_func destroy;
} mqtt_funcs;

static void* mqtt_lib_handle = NULL;
static MQTTAsync mqtt_client = NULL;
static MQTT_Callback_Connection connection_callback = NULL;
static MQTT_Callback_Message message_callback = NULL;
static int mqtt_state = 5; // MQTT_DISCONNECTED

// MQTT callbacks
static void connectionLost(void* context, char* cause) {
    (void)context;
    fprintf(stderr, "MQTT: Connection lost: %s\n", cause ? cause : "unknown");
    mqtt_state = 5; // MQTT_DISCONNECTED
    if (connection_callback) {
        connection_callback(mqtt_state);
    }
}

static int messageArrived(void* context, char* topicName, int topicLen, MQTTAsync_message* message) {
    (void)context;
    (void)topicLen;

    if (message_callback && message->payload) {
        char* payload = malloc(message->payloadlen + 1);
        if (payload) {
            memcpy(payload, message->payload, message->payloadlen);
            payload[message->payloadlen] = '\0';
            message_callback(topicName, payload);
            free(payload);
        }
    }

    mqtt_funcs.freeMessage(&message);
    mqtt_funcs.free(topicName);
    return 1;
}

static void onConnectSuccess(void* context, MQTTAsync_successData* response) {
    (void)context;
    (void)response;
    printf("MQTT: Connected successfully\n");
    mqtt_state = 4; // MQTT_CONNECTED
    if (connection_callback) {
        connection_callback(mqtt_state);
    }
}

static void onConnectFailure(void* context, MQTTAsync_failureData* response) {
    (void)context;
    fprintf(stderr, "MQTT: Connection failed, code: %d\n", response ? response->code : -1);
    mqtt_state = 5; // MQTT_DISCONNECTED
    if (connection_callback) {
        connection_callback(mqtt_state);
    }
}

// Load MQTT library dynamically
static int load_mqtt_library(void) {
    // Try different library names
    const char* lib_names[] = {
        "libpaho-mqtt3a.so",
        "libpaho-mqtt3a.so.1",
        "/usr/lib/libpaho-mqtt3a.so",
        "/usr/local/lib/libpaho-mqtt3a.so"
    };

    for (size_t i = 0; i < sizeof(lib_names) / sizeof(lib_names[0]); i++) {
        mqtt_lib_handle = dlopen(lib_names[i], RTLD_LAZY);
        if (mqtt_lib_handle) {
            printf("MQTT: Loaded library: %s\n", lib_names[i]);
            break;
        }
    }

    if (!mqtt_lib_handle) {
        fprintf(stderr, "MQTT: Failed to load Paho MQTT library: %s\n", dlerror());
        return -1;
    }

    // Load function pointers
    mqtt_funcs.create = dlsym(mqtt_lib_handle, "MQTTAsync_create");
    mqtt_funcs.connect = dlsym(mqtt_lib_handle, "MQTTAsync_connect");
    mqtt_funcs.disconnect = dlsym(mqtt_lib_handle, "MQTTAsync_disconnect");
    mqtt_funcs.subscribe = dlsym(mqtt_lib_handle, "MQTTAsync_subscribe");
    mqtt_funcs.unsubscribe = dlsym(mqtt_lib_handle, "MQTTAsync_unsubscribe");
    mqtt_funcs.setCallbacks = dlsym(mqtt_lib_handle, "MQTTAsync_setCallbacks");
    mqtt_funcs.freeMessage = dlsym(mqtt_lib_handle, "MQTTAsync_freeMessage");
    mqtt_funcs.free = dlsym(mqtt_lib_handle, "MQTTAsync_free");
    mqtt_funcs.destroy = dlsym(mqtt_lib_handle, "MQTTAsync_destroy");

    if (!mqtt_funcs.create || !mqtt_funcs.connect || !mqtt_funcs.subscribe) {
        fprintf(stderr, "MQTT: Failed to load required functions\n");
        dlclose(mqtt_lib_handle);
        mqtt_lib_handle = NULL;
        return -1;
    }

    return 0;
}

int MQTT_Init(const char *broker, int port, MQTT_Callback_Connection stateCallback, MQTT_Callback_Message messageCallback) {
    connection_callback = stateCallback;
    message_callback = messageCallback;

    if (load_mqtt_library() != 0) {
        return -1;
    }

    // Create MQTT client with provided broker and port
    char serverURI[128];
    snprintf(serverURI, sizeof(serverURI), "tcp://%s:%d", broker, port);
    printf("MQTT: Connecting to broker at %s\n", serverURI);

    char clientId[64];
    snprintf(clientId, sizeof(clientId), "photo_booth_%d", getpid());

    int rc = mqtt_funcs.create(&mqtt_client, serverURI, clientId,
                               MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (rc != 0) {
        fprintf(stderr, "MQTT: Failed to create client, error: %d\n", rc);
        return -1;
    }

    // Set callbacks
    mqtt_funcs.setCallbacks(mqtt_client, NULL, connectionLost, messageArrived, NULL);

    // Connect
    MQTTAsync_connectOptions conn_opts = MQTTAsync_connectOptions_initializer;
    conn_opts.keepAliveInterval = 20;
    conn_opts.cleansession = 1;
    conn_opts.onSuccess = onConnectSuccess;
    conn_opts.onFailure = onConnectFailure;
    conn_opts.context = NULL;

    mqtt_state = 2; // MQTT_CONNECTING
    rc = mqtt_funcs.connect(mqtt_client, &conn_opts);
    if (rc != 0) {
        fprintf(stderr, "MQTT: Failed to connect, error: %d\n", rc);
        mqtt_state = 5; // MQTT_DISCONNECTED
        return -1;
    }

    printf("MQTT: Initialization complete, connecting...\n");
    return 0;
}

void MQTT_Cleanup(void) {
    if (mqtt_client && mqtt_funcs.destroy) {
        MQTTAsync_disconnectOptions disc_opts = MQTTAsync_disconnectOptions_initializer;
        if (mqtt_funcs.disconnect) {
            mqtt_funcs.disconnect(mqtt_client, &disc_opts);
        }
        mqtt_funcs.destroy(&mqtt_client);
        mqtt_client = NULL;
    }

    if (mqtt_lib_handle) {
        dlclose(mqtt_lib_handle);
        mqtt_lib_handle = NULL;
    }

    printf("MQTT: Cleanup complete\n");
}

int MQTT_Subscribe(const char *topic) {
    if (!mqtt_client || mqtt_state != 4) {
        fprintf(stderr, "MQTT: Cannot subscribe, not connected\n");
        return -1;
    }

    MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
    int rc = mqtt_funcs.subscribe(mqtt_client, topic, 0, &opts);
    if (rc != 0) {
        fprintf(stderr, "MQTT: Subscribe failed, error: %d\n", rc);
        return -1;
    }

    fprintf(stderr, "MQTT: Subscribed to: %s\n", topic);
    return 0;
}

int MQTT_Unsubscribe(const char *topic) {
    if (!mqtt_client) {
        return -1;
    }

    MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
    int rc = mqtt_funcs.unsubscribe(mqtt_client, topic, &opts);
    if (rc != 0) {
        fprintf(stderr, "MQTT: Unsubscribe failed, error: %d\n", rc);
        return -1;
    }

    printf("MQTT: Unsubscribed from: %s\n", topic);
    return 0;
}

int MQTT_Publish(const char *topic, const char *payload, int qos, int retained) {
    (void)topic;
    (void)payload;
    (void)qos;
    (void)retained;
    // Not needed for gesture detection, can implement later if needed
    fprintf(stderr, "MQTT: Publish not implemented\n");
    return -1;
}
