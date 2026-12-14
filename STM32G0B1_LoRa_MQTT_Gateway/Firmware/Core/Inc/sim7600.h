#ifndef SIM7600_H
#define SIM7600_H
#include "serial_port.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef void (*sim7600_mqtt_rx_cb_t)(const char *topic, const char *payload, void *context);

typedef struct {
    const char *apn;
    const char *apn_user;
    const char *apn_password;
    uint8_t apn_auth; /* 0 none, 1 PAP, 2 CHAP */
} sim7600_pdp_config_t;

typedef struct {
    serial_port_t *serial;
    char line[256];
    uint16_t line_len;
    uint8_t parser_state;
    uint16_t rx_topic_expected, rx_payload_expected;
    uint16_t rx_topic_used, rx_payload_used;
    char rx_topic[128];
    char rx_payload[1024];
    sim7600_mqtt_rx_cb_t mqtt_callback;
    void *mqtt_callback_context;
    bool mqtt_connected;
    bool mqtt_pub_ok;
    bool mqtt_sub_ok;
    bool initialized;
} sim7600_t;

void SIM7600_InitStruct(sim7600_t *m, serial_port_t *serial);
void SIM7600_SetMqttCallback(sim7600_t *m, sim7600_mqtt_rx_cb_t cb, void *context);
bool SIM7600_BringUpPDP(sim7600_t *m, const sim7600_pdp_config_t *pdp);
bool SIM7600_MQTTConnect(sim7600_t *m, const char *client_id, const char *host,
                         uint16_t port, uint16_t keepalive,
                         const char *username, const char *password);
bool SIM7600_MQTTPublish(sim7600_t *m, const char *topic, const char *payload, uint8_t qos);
bool SIM7600_MQTTSubscribe(sim7600_t *m, const char *topic, uint8_t qos);
void SIM7600_MQTTDisconnect(sim7600_t *m);
void SIM7600_Poll(sim7600_t *m);
bool SIM7600_MQTTIsConnected(const sim7600_t *m);
bool SIM7600_SMS_Send(sim7600_t *m, const char *phone_number, const char *message);
bool SIM7600_SMS_ReadUnread(sim7600_t *m, char *out, size_t out_size);
#endif
