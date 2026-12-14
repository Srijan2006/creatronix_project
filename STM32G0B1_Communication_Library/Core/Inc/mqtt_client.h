#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef int (*mqtt_write_fn)(const uint8_t *data, size_t len, uint32_t timeout_ms);
typedef int (*mqtt_read_fn)(uint8_t *data, size_t cap, uint32_t timeout_ms);
typedef struct {
    mqtt_write_fn write;
    mqtt_read_fn read;
    uint16_t packet_id;
    uint8_t rx[512];
} mqtt_client_t;

void MQTT_Init(mqtt_client_t *c, mqtt_write_fn w, mqtt_read_fn r);
bool MQTT_Connect(mqtt_client_t *c, const char *client_id,
                  const char *username, const char *password, uint16_t keepalive);
bool MQTT_Publish(mqtt_client_t *c, const char *topic, const char *payload, uint8_t qos);
bool MQTT_Subscribe(mqtt_client_t *c, const char *topic, uint8_t qos);
bool MQTT_Poll(mqtt_client_t *c, uint32_t timeout_ms);
bool MQTT_Disconnect(mqtt_client_t *c);
#endif
