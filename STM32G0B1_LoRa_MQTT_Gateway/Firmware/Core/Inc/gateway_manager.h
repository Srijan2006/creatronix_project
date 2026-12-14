#ifndef GATEWAY_MANAGER_H
#define GATEWAY_MANAGER_H
#include "lora_gateway.h"
#include <stdint.h>
typedef struct {lora_gateway_t*lora;uint32_t cycles,online_nodes,last_poll_ms;} gateway_manager_t;
void GatewayManager_Init(gateway_manager_t*,lora_gateway_t*);
void GatewayManager_Poll(gateway_manager_t*);
uint32_t GatewayManager_CountOnline(const gateway_manager_t*);
#endif
