#include "lora_gateway.h"
#include "app_config.h"
#include <string.h>

static bool send_frame(lora_gateway_t *gw, const lora_frame_t *f)
{
    uint8_t raw[250], n=0;
    return LoraFrame_Encode(f,raw,sizeof(raw),&n) && SX1276_Send(gw->radio,raw,n,1500u);
}

static bool receive_frame(lora_gateway_t *gw, lora_frame_t *f, int16_t *rssi, uint32_t timeout)
{
    uint8_t raw[250], n=0;
    return SX1276_Receive(gw->radio,raw,&n,sizeof(raw),rssi,timeout) && LoraFrame_Decode(raw,n,f);
}

void LoraGateway_Init(lora_gateway_t *gw, sx1276_t *radio, uint8_t id)
{
    memset(gw,0,sizeof(*gw)); gw->radio=radio; gw->gateway_id=id; gw->next_command_id=1u;
}

void LoraGateway_SetResultCallback(lora_gateway_t *gw, gateway_command_result_cb_t cb, void *context)
{
    if (gw) { gw->result_cb=cb; gw->result_context=context; }
}

bool LoraGateway_QueueCommand(lora_gateway_t *gw, uint8_t node, uint8_t command, int16_t value, uint16_t *id)
{
    if (!gw || node==0u || node>GW_NODE_MAX) return false;
    for (uint8_t i=0;i<GW_COMMAND_QUEUE_LENGTH;i++) if (!gw->commands[i].used) {
        gw->commands[i].used=true; gw->commands[i].node_id=node;
        gw->commands[i].command.command_id=gw->next_command_id++;
        gw->commands[i].command.command=command; gw->commands[i].command.value=value;
        if (id) *id=gw->commands[i].command.command_id;
        return true;
    }
    return false;
}

static gateway_command_slot_t *find_command(lora_gateway_t *gw, uint8_t node)
{
    for (uint8_t i=0;i<GW_COMMAND_QUEUE_LENGTH;i++) if (gw->commands[i].used && gw->commands[i].node_id==node) return &gw->commands[i];
    return NULL;
}

static void service_downlink(lora_gateway_t *gw, uint8_t node)
{
    gateway_command_slot_t *slot=find_command(gw,node);
    if (!slot) return;
    lora_frame_t tx={0}; tx.type=LORA_MSG_COMMAND; tx.source=gw->gateway_id; tx.destination=node;
    tx.sequence=++gw->sequence; tx.payload_len=5u; LoraCommand_Encode(&slot->command,tx.payload);
    bool success=false;
    if (send_frame(gw,&tx)) {
        lora_frame_t rx; int16_t rssi=0;
        if (receive_frame(gw,&rx,&rssi,LORA_COMMAND_ACK_MS) && rx.type==LORA_MSG_ACK && rx.source==node && rx.payload_len==3u) {
            uint16_t ackid=(uint16_t)rx.payload[0] | ((uint16_t)rx.payload[1]<<8);
            success=(ackid==slot->command.command_id && rx.payload[2]==0u);
        }
    }
    if (gw->result_cb) gw->result_cb(slot->command.command_id,node,success,gw->result_context);
    if (success) slot->used=false;
}

void LoraGateway_PollAll(lora_gateway_t *gw)
{
    if (!gw || !gw->radio) return;
    for (uint8_t node=1u; node<=GW_NODE_MAX; ++node) {
        lora_frame_t poll={0}; poll.type=LORA_MSG_POLL; poll.source=gw->gateway_id;
        poll.destination=node; poll.sequence=++gw->sequence;
        if (send_frame(gw,&poll)) {
            lora_frame_t rx; int16_t rssi=0;
            if (receive_frame(gw,&rx,&rssi,LORA_NODE_RESPONSE_MS) &&
                rx.type==LORA_MSG_TELEMETRY && rx.source==node && rx.destination==gw->gateway_id &&
                LoraTelemetry_Decode(rx.payload,rx.payload_len,&gw->nodes[node].telemetry)) {
                gw->nodes[node].online=true; gw->nodes[node].rssi_dbm=rssi;
                gw->nodes[node].last_seen_ms=HAL_GetTick();
                service_downlink(gw,node);
            } else {
                gw->nodes[node].online=false;
            }
        } else {
            gw->nodes[node].online=false;
        }
        HAL_Delay(LORA_INTER_NODE_GAP_MS);
    }
}

const gateway_node_t *LoraGateway_GetNode(const lora_gateway_t *gw, uint8_t node)
{
    if (!gw || node==0u || node>GW_NODE_MAX) return NULL;
    return &gw->nodes[node];
}
