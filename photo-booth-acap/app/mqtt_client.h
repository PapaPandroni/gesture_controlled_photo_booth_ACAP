/**
 * MQTT.h
 * Fred Juhlin 2025
 * Version 2.0
 *
 * Adapted for Photo Booth ACAP - Simplified version
 * Uses mqtt_client_simple.c implementation
 */

#ifndef _MQTT_Service_H_
#define _MQTT_Service_H_

#ifdef  __cplusplus
extern "C" {
#endif

#define MQTT_INITIALIZING  1
#define MQTT_CONNECTING    2
#define MQTT_DISCONNECTING 3
#define MQTT_CONNECTED     4
#define MQTT_DISCONNECTED  5
#define MQTT_RECONNECTING  6
#define MQTT_RECONNECTED   7


typedef void (*MQTT_Callback_Connection) (int state);
typedef void (*MQTT_Callback_Message) (const char *topic, const char *payload);

// Implemented functions in mqtt_client_simple.c
int    MQTT_Init( const char *broker, int port, MQTT_Callback_Connection stateCallback, MQTT_Callback_Message messageCallback );
void   MQTT_Cleanup();
int    MQTT_Publish( const char *topic, const char *payload, int qos, int retained );  // Stub - not implemented
int    MQTT_Subscribe( const char *topic );
int    MQTT_Unsubscribe( const char *topic );

#ifdef  __cplusplus
  }
#endif

#endif
