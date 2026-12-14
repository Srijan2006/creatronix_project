#ifndef LORA_NODE_APP_H
#define LORA_NODE_APP_H
#include "sx1276.h"
#include "lora_protocol.h"
#include <stdbool.h>
#include <stdint.h>

typedef void (*lora_node_apply_command_cb_t)(uint8_t command, int16_t value, void *context);
typedef void (*lora_node_read_sensor_cb_t)(lora_telemetry_t *sample, void *context);

typedef struct {
    sx1276_t *radio;
    uint8_t node_id;
    uint8_t gateway_id;
    uint16_t sequence;
    lora_node_read_sensor_cb_t read_sensor;
    lora_node_apply_command_cb_t apply_command;
    void *context;
} lora_node_app_t;

void LoraNode_Init(lora_node_app_t *node, sx1276_t *radio, uint8_t node_id,
                   lora_node_read_sensor_cb_t read_sensor,
                   lora_node_apply_command_cb_t apply_command, void *context);
void LoraNode_RunOnce(lora_node_app_t *node, uint32_t receive_window_ms);
#endif
