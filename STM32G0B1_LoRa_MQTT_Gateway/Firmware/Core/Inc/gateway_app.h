#ifndef GATEWAY_APP_H
#define GATEWAY_APP_H
#include "lora_gateway.h"
#include "sim7600.h"
#include "app_config.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    lora_gateway_t *lora;
    sim7600_t *modem;
    uint32_t last_report_ms;
    uint32_t last_reconnect_ms;
    uint32_t report_sequence;
    char telemetry_json[MQTT_PAYLOAD_BUFFER_SIZE];
    bool mqtt_ready;
    bool telemetry_pending;
} gateway_app_t;

void GatewayApp_Init(gateway_app_t *app, lora_gateway_t *lora, sim7600_t *modem);
void GatewayApp_Poll(gateway_app_t *app);
#endif
