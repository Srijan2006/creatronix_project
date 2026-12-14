#include "lora_node_app.h"
#include "app_config.h"
#include <string.h>

static bool node_send(lora_node_app_t *node, const lora_frame_t *frame)
{
    uint8_t raw[250], len=0;
    return LoraFrame_Encode(frame,raw,sizeof(raw),&len) && SX1276_Send(node->radio,raw,len,1200u);
}

void LoraNode_Init(lora_node_app_t *node, sx1276_t *radio, uint8_t id,
                   lora_node_read_sensor_cb_t read_cb,
                   lora_node_apply_command_cb_t command_cb, void *ctx)
{
    memset(node,0,sizeof(*node)); node->radio=radio; node->node_id=id; node->gateway_id=0u;
    node->read_sensor=read_cb; node->apply_command=command_cb; node->context=ctx;
}

void LoraNode_RunOnce(lora_node_app_t *node, uint32_t window_ms)
{
    if (!node || !node->radio) return;
    uint8_t raw[250], n=0; int16_t rssi=0;
    if (!SX1276_Receive(node->radio,raw,&n,sizeof(raw),&rssi,window_ms)) return;
    lora_frame_t rx;
    if (!LoraFrame_Decode(raw,n,&rx) || rx.type!=LORA_MSG_POLL ||
        (rx.destination!=node->node_id && rx.destination!=0xFFu)) return;

    lora_telemetry_t sample={0};
    if (node->read_sensor) node->read_sensor(&sample,node->context);
    lora_frame_t tx={0}; tx.type=LORA_MSG_TELEMETRY; tx.source=node->node_id;
    tx.destination=rx.source; tx.sequence=++node->sequence; tx.payload_len=9u;
    LoraTelemetry_Encode(&sample,tx.payload);
    (void)node_send(node,&tx);

    /* The gateway may send one command immediately after receiving this telemetry. */
    uint8_t raw_capacity=(uint8_t)sizeof(raw);
    if (SX1276_Receive(node->radio,raw,&n,raw_capacity,&rssi,LORA_COMMAND_ACK_MS)) {
        if (LoraFrame_Decode(raw,n,&rx) && rx.type==LORA_MSG_COMMAND &&
            rx.destination==node->node_id) {
            lora_command_t command;
            if (LoraCommand_Decode(rx.payload,rx.payload_len,&command)) {
                if (node->apply_command) node->apply_command(command.command,command.value,node->context);
                lora_frame_t ack={0}; ack.type=LORA_MSG_ACK; ack.source=node->node_id;
                ack.destination=rx.source; ack.sequence=++node->sequence; ack.payload_len=3u;
                ack.payload[0]=(uint8_t)command.command_id; ack.payload[1]=(uint8_t)(command.command_id>>8); ack.payload[2]=0u;
                (void)node_send(node,&ack);
            }
        }
    }
}
