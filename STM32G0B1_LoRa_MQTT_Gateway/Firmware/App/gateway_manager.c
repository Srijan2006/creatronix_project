#include "gateway_manager.h"
#include "app_config.h"
#include "stm32g0xx_hal.h"
void GatewayManager_Init(gateway_manager_t*m,lora_gateway_t*l){if(m){m->lora=l;m->cycles=0;m->online_nodes=0;m->last_poll_ms=0;}}
void GatewayManager_Poll(gateway_manager_t*m){if(!m||!m->lora)return;LoraGateway_PollAll(m->lora);m->online_nodes=GatewayManager_CountOnline(m);m->cycles++;m->last_poll_ms=HAL_GetTick();}
uint32_t GatewayManager_CountOnline(const gateway_manager_t*m){if(!m||!m->lora)return 0;uint32_t n=0;for(uint8_t i=1;i<=GATEWAY_NODE_COUNT;i++)if(m->lora->nodes[i].online)n++;return n;}
