#ifndef LORA_GATEWAY_H
#define LORA_GATEWAY_H
#include "sx1276.h"
#include "lora_protocol.h"
#include <stdbool.h>
#include <stdint.h>

#define GW_NODE_MAX 20u
#define GW_COMMAND_QUEUE_LENGTH 20u

typedef struct {
    bool online;
    lora_telemetry_t telemetry;
    int16_t rssi_dbm;
    uint32_t last_seen_ms;
} gateway_node_t;

typedef struct {
    uint8_t node_id;
    lora_command_t command;
    bool used;
} gateway_command_slot_t;

typedef void (*gateway_command_result_cb_t)(uint16_t command_id, uint8_t node_id, bool success, void *context);

typedef struct {
    sx1276_t *radio;
    uint8_t gateway_id;
    uint16_t sequence;
    gateway_node_t nodes[GW_NODE_MAX + 1u];
    gateway_command_slot_t commands[GW_COMMAND_QUEUE_LENGTH];
    uint16_t next_command_id;
    gateway_command_result_cb_t result_cb;
    void *result_context;
} lora_gateway_t;

void LoraGateway_Init(lora_gateway_t *gw, sx1276_t *radio, uint8_t gateway_id);
bool LoraGateway_QueueCommand(lora_gateway_t *gw, uint8_t node_id, uint8_t command, int16_t value, uint16_t *command_id);
void LoraGateway_SetResultCallback(lora_gateway_t *gw, gateway_command_result_cb_t cb, void *context);
void LoraGateway_PollAll(lora_gateway_t *gw);
const gateway_node_t *LoraGateway_GetNode(const lora_gateway_t *gw, uint8_t node_id);
#endif
