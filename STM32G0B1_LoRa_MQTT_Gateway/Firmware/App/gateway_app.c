#include "gateway_app.h"
#include "app_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool json_int(const char *json, const char *key, long *value)
{
    char name[40];
    if (snprintf(name,sizeof(name),"\"%s\"",key) <= 0) return false;
    const char *p=strstr(json,name);
    if (!p) return false;
    p=strchr(p,':'); if (!p) return false;
    *value=strtol(p+1,NULL,10);
    return true;
}

static void mqtt_message_received(const char *topic, const char *payload, void *context)
{
    gateway_app_t *app=(gateway_app_t *)context;
    if (!app || strcmp(topic,MQTT_COMMAND_TOPIC)!=0) return;
    long node=0, command=0, value=0, requested_id=0;
    uint16_t assigned_id=0u;
    if (!json_int(payload,"node_id",&node) || !json_int(payload,"command",&command) ||
        !json_int(payload,"value",&value)) return;
    if (!LoraGateway_QueueCommand(app->lora,(uint8_t)node,(uint8_t)command,
                                  (int16_t)value,&assigned_id)) return;
    if (json_int(payload,"command_id",&requested_id) && requested_id>0) {
        for (uint8_t i=0u;i<GW_COMMAND_QUEUE_LENGTH;i++) {
            if (app->lora->commands[i].used &&
                app->lora->commands[i].command.command_id==assigned_id) {
                app->lora->commands[i].command.command_id=(uint16_t)requested_id;
                break;
            }
        }
    }
}

static void command_result(uint16_t id, uint8_t node, bool success, void *context)
{
    gateway_app_t *app=(gateway_app_t *)context;
    char json[160];
    if (!app || !SIM7600_MQTTIsConnected(app->modem)) return;
    (void)snprintf(json,sizeof(json),
        "{\"device_id\":\"%s\",\"command_id\":%u,\"node_id\":%u,\"status\":\"%s\"}",
        DEVICE_ID,(unsigned int)id,(unsigned int)node,success?"applied":"no_ack");
    (void)SIM7600_MQTTPublish(app->modem,MQTT_ACK_TOPIC,json,MQTT_QOS);
}

static bool build_telemetry_json(gateway_app_t *app)
{
    size_t used=0u; unsigned int online=0u;
    int n=snprintf(app->telemetry_json,sizeof(app->telemetry_json),
        "{\"device_id\":\"%s\",\"seq\":%lu,\"uptime_ms\":%lu,\"period_s\":300,\"node_count\":20,\"nodes\":[",
        DEVICE_ID,(unsigned long)app->report_sequence,(unsigned long)HAL_GetTick());
    if (n<0 || (size_t)n>=sizeof(app->telemetry_json)) return false;
    used=(size_t)n;
    for (uint8_t id=1u;id<=GW_NODE_MAX;id++) {
        const gateway_node_t *node=LoraGateway_GetNode(app->lora,id);
        if (id>1u) { if (used+1u>=sizeof(app->telemetry_json)) return false; app->telemetry_json[used++]=','; }
        if (node && node->online) online++;
        int16_t t=(node && node->online)?node->telemetry.temperature_centi_c:0;
        uint16_t h=(node && node->online)?node->telemetry.humidity_centi_pct:0u;
        uint16_t bat=(node && node->online)?node->telemetry.battery_mv:0u;
        uint16_t count=(node && node->online)?node->telemetry.sample_counter:0u;
        int rssi=(node && node->online)?node->rssi_dbm:0;
        int nn=snprintf(app->telemetry_json+used,sizeof(app->telemetry_json)-used,
            "{\"id\":%u,\"online\":%s,\"temperature_c\":%d.%02d,\"humidity_pct\":%u.%02u,\"battery_mv\":%u,\"samples\":%u,\"rssi_dbm\":%d,\"flags\":%u}",
            (unsigned int)id,(node && node->online)?"true":"false",
            (int)(t/100),(int)abs(t%100),(unsigned int)(h/100u),(unsigned int)(h%100u),
            (unsigned int)bat,(unsigned int)count,rssi,
            (unsigned int)((node && node->online)?node->telemetry.flags:0u));
        if (nn<0 || (size_t)nn>=sizeof(app->telemetry_json)-used) return false;
        used+=(size_t)nn;
    }
    n=snprintf(app->telemetry_json+used,sizeof(app->telemetry_json)-used,
        "],\"online_count\":%u}",online);
    return n>0 && (size_t)n<sizeof(app->telemetry_json)-used;
}

void GatewayApp_Init(gateway_app_t *app, lora_gateway_t *lora, sim7600_t *modem)
{
    memset(app,0,sizeof(*app)); app->lora=lora; app->modem=modem;
    SIM7600_SetMqttCallback(modem,mqtt_message_received,app);
    LoraGateway_SetResultCallback(lora,command_result,app);
    app->last_report_ms=HAL_GetTick()-TELEMETRY_INTERVAL_MS; /* publish immediately after boot */
}

void GatewayApp_Poll(gateway_app_t *app)
{
    if (!app) return;
    SIM7600_Poll(app->modem);
    uint32_t now=HAL_GetTick();
    if (!SIM7600_MQTTIsConnected(app->modem) && (now-app->last_reconnect_ms)>30000u) {
        app->last_reconnect_ms=now;
        /* Reconnect policy is handled by board main after modem/APN recovery if connection drops. */
    }
    if ((now-app->last_report_ms)>=TELEMETRY_INTERVAL_MS) {
        app->last_report_ms=now;
        LoraGateway_PollAll(app->lora);
        app->report_sequence++;
        app->telemetry_pending=build_telemetry_json(app);
    }
    if (app->telemetry_pending && SIM7600_MQTTIsConnected(app->modem)) {
        if (SIM7600_MQTTPublish(app->modem,MQTT_TELEMETRY_TOPIC,app->telemetry_json,MQTT_QOS))
            app->telemetry_pending=false;
    }
}
