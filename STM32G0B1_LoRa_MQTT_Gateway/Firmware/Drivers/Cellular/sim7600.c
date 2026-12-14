#include "sim7600.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define PARSER_LINE       0u
#define PARSER_TOPIC      1u
#define PARSER_PAYLOAD    2u
#define PARSER_SKIP_EOL   3u

static void process_line(sim7600_t *m, const char *line)
{
    unsigned int client=0u, a=0u, b=0u;
    if (sscanf(line, "+CMQTTRXSTART: %u,%u,%u", &client, &a, &b) == 3) {
        m->rx_topic_expected=(uint16_t)((a < sizeof(m->rx_topic)) ? a : sizeof(m->rx_topic)-1u);
        m->rx_payload_expected=(uint16_t)((b < sizeof(m->rx_payload)) ? b : sizeof(m->rx_payload)-1u);
        m->rx_topic_used=0u; m->rx_payload_used=0u;
    } else if (sscanf(line, "+CMQTTRXTOPIC: %u,%u", &client, &a) == 2) {
        m->rx_topic_expected=(uint16_t)((a < sizeof(m->rx_topic)) ? a : sizeof(m->rx_topic)-1u);
        m->rx_topic_used=0u; m->parser_state=PARSER_TOPIC;
    } else if (sscanf(line, "+CMQTTRXPAYLOAD: %u,%u", &client, &a) == 2) {
        m->rx_payload_expected=(uint16_t)((a < sizeof(m->rx_payload)) ? a : sizeof(m->rx_payload)-1u);
        m->rx_payload_used=0u; m->parser_state=PARSER_PAYLOAD;
    } else if (strstr(line, "+CMQTTRXEND:") != NULL) {
        m->rx_topic[m->rx_topic_used]='\0';
        m->rx_payload[m->rx_payload_used]='\0';
        if (m->mqtt_callback != NULL)
            m->mqtt_callback(m->rx_topic,m->rx_payload,m->mqtt_callback_context);
    } else if (strstr(line, "+CMQTTCONNECT: 0,0") != NULL) {
        m->mqtt_connected=true;
    } else if (strstr(line, "+CMQTTDISC:") != NULL) {
        m->mqtt_connected=false;
    } else if (strstr(line, "+CMQTTPUB: 0,0") != NULL) {
        m->mqtt_pub_ok=true;
    } else if (strstr(line, "+CMQTTSUB: 0,0") != NULL) {
        m->mqtt_sub_ok=true;
    }
}

static void parser_feed(sim7600_t *m, uint8_t c)
{
    if (m->parser_state == PARSER_TOPIC) {
        if (m->rx_topic_used < sizeof(m->rx_topic)-1u) m->rx_topic[m->rx_topic_used++] = (char)c;
        if (m->rx_topic_used >= m->rx_topic_expected) m->parser_state=PARSER_SKIP_EOL;
        return;
    }
    if (m->parser_state == PARSER_PAYLOAD) {
        if (m->rx_payload_used < sizeof(m->rx_payload)-1u) m->rx_payload[m->rx_payload_used++] = (char)c;
        if (m->rx_payload_used >= m->rx_payload_expected) m->parser_state=PARSER_SKIP_EOL;
        return;
    }
    if (m->parser_state == PARSER_SKIP_EOL) {
        if (c == '\n') m->parser_state=PARSER_LINE;
        return;
    }
    if (c == '\n') {
        m->line[m->line_len]='\0';
        process_line(m,m->line);
        m->line_len=0u;
    } else if (c != '\r' && m->line_len < sizeof(m->line)-1u) {
        m->line[m->line_len++]=(char)c;
    }
}

static bool wait_text(sim7600_t *m, const char *token, char *capture, size_t cap, uint32_t timeout)
{
    size_t used=0u;
    uint32_t start=HAL_GetTick();
    if (capture && cap) capture[0]='\0';
    while ((HAL_GetTick()-start) < timeout) {
        uint8_t c;
        if (SerialPort_ReadByte(m->serial,&c,10u)) {
            parser_feed(m,c);
            if (capture && cap && used+1u<cap) { capture[used++]=(char)c; capture[used]='\0'; }
            if (capture && strstr(capture,"\r\nERROR") != NULL) return false;
            if (capture && strstr(capture,"+CME ERROR") != NULL) return false;
            if (token && capture && strstr(capture,token) != NULL) return true;
        }
    }
    return false;
}

static bool at_command_capture(sim7600_t *m, const char *cmd, const char *expected,
                               uint32_t timeout, char *response, size_t response_size)
{
    size_t n=strlen(cmd);
    if (!SerialPort_Write(m->serial,(const uint8_t *)cmd,(uint16_t)n)) return false;
    if (!SerialPort_Write(m->serial,(const uint8_t *)"\r\n",2u)) return false;
    return wait_text(m,expected,response,response_size,timeout);
}

static bool at_command(sim7600_t *m, const char *cmd, const char *expected, uint32_t timeout)
{
    char response[512];
    return at_command_capture(m,cmd,expected,timeout,response,sizeof(response));
}

static bool at_prompt_data(sim7600_t *m, const char *cmd, const uint8_t *data, uint16_t len, uint32_t timeout)
{
    char response[256];
    size_t n=strlen(cmd);
    if (!SerialPort_Write(m->serial,(const uint8_t *)cmd,(uint16_t)n) ||
        !SerialPort_Write(m->serial,(const uint8_t *)"\r\n",2u)) return false;
    if (!wait_text(m,">",response,sizeof(response),timeout)) return false;
    if (!SerialPort_Write(m->serial,data,len)) return false;
    return wait_text(m,"OK",response,sizeof(response),timeout);
}

void SIM7600_InitStruct(sim7600_t *m, serial_port_t *serial)
{
    memset(m,0,sizeof(*m)); m->serial=serial; m->parser_state=PARSER_LINE;
}

void SIM7600_SetMqttCallback(sim7600_t *m, sim7600_mqtt_rx_cb_t cb, void *ctx)
{
    if (m) { m->mqtt_callback=cb; m->mqtt_callback_context=ctx; }
}

bool SIM7600_BringUpPDP(sim7600_t *m, const sim7600_pdp_config_t *pdp)
{
    char cmd[256], response[512];
    if (!m || !pdp || !pdp->apn) return false;
    if (pdp->apn[0] && strstr(pdp->apn,"YOUR_")!=NULL) return false;
    if (!at_command(m,"AT","OK",2000u)) return false;
    (void)at_command(m,"ATE0","OK",2000u);
    (void)at_command(m,"AT+CMEE=2","OK",2000u);
    if (!at_command_capture(m,"AT+CPIN?","OK",5000u,response,sizeof(response)) ||
        strstr(response,"READY")==NULL) return false;
    if (!at_command(m,"AT+CSQ","OK",3000u)) return false;
    /* Registered states 1 (home) and 5 (roaming) are accepted. */
    bool registered=false;
    if (at_command_capture(m,"AT+CEREG?","OK",5000u,response,sizeof(response)))
        registered=(strstr(response,",1")!=NULL || strstr(response,",5")!=NULL);
    if (!registered && at_command_capture(m,"AT+CGREG?","OK",5000u,response,sizeof(response)))
        registered=(strstr(response,",1")!=NULL || strstr(response,",5")!=NULL);
    if (!registered) return false;
    /* Empty APN leaves the modem/operator's pre-provisioned PDP context untouched. */
    if (pdp->apn[0]) {
        (void)snprintf(cmd,sizeof(cmd),"AT+CGDCONT=1,\"IP\",\"%s\"",pdp->apn);
        if (!at_command(m,cmd,"OK",3000u)) return false;
        if (pdp->apn_user && pdp->apn_user[0] && pdp->apn_password) {
            (void)snprintf(cmd,sizeof(cmd),"AT+CGAUTH=1,%u,\"%s\",\"%s\"",
                (unsigned int)pdp->apn_auth,pdp->apn_user,pdp->apn_password);
            if (!at_command(m,cmd,"OK",3000u)) return false;
        }
    }
    m->initialized=true;
    return true;
}

bool SIM7600_MQTTConnect(sim7600_t *m, const char *client_id, const char *host,
                         uint16_t port, uint16_t keepalive,
                         const char *username, const char *password)
{
    char cmd[384];
    if (!m || !m->initialized || !client_id || !host) return false;
    if (!at_command(m,"AT+CMQTTSTART","OK",15000u)) return false;
    (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTACCQ=0,\"%s\"",client_id);
    if (!at_command(m,cmd,"OK",5000u)) return false;
    if (username && username[0])
        (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTCONNECT=0,\"tcp://%s:%u\",%u,1,\"%s\",\"%s\"",
            host,port,keepalive,username,(password ? password : ""));
    else
        (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTCONNECT=0,\"tcp://%s:%u\",%u,1",host,port,keepalive);
    m->mqtt_connected=false;
    if (!at_command(m,cmd,"OK",30000u)) return false;
    uint32_t start=HAL_GetTick();
    while ((HAL_GetTick()-start)<30000u) {
        SIM7600_Poll(m);
        if (m->mqtt_connected) return true;
        HAL_Delay(5u);
    }
    return false;
}

bool SIM7600_MQTTPublish(sim7600_t *m, const char *topic, const char *payload, uint8_t qos)
{
    char cmd[64];
    if (!m || !m->mqtt_connected || !topic || !payload || qos>1u) return false;
    uint16_t tl=(uint16_t)strlen(topic), pl=(uint16_t)strlen(payload);
    (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTTOPIC=0,%u",tl);
    if (!at_prompt_data(m,cmd,(const uint8_t *)topic,tl,5000u)) return false;
    (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTPAYLOAD=0,%u",pl);
    if (!at_prompt_data(m,cmd,(const uint8_t *)payload,pl,5000u)) return false;
    m->mqtt_pub_ok=false;
    (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTPUB=0,%u,60",(unsigned int)qos);
    if (!at_command(m,cmd,"OK",15000u)) return false;
    uint32_t start=HAL_GetTick();
    while ((HAL_GetTick()-start)<15000u) {
        SIM7600_Poll(m);
        if (m->mqtt_pub_ok) return true;
        HAL_Delay(2u);
    }
    return false;
}

bool SIM7600_MQTTSubscribe(sim7600_t *m, const char *topic, uint8_t qos)
{
    char cmd[96]; char response[256];
    if (!m || !m->mqtt_connected || !topic || qos>1u) return false;
    uint16_t len=(uint16_t)strlen(topic);
    (void)snprintf(cmd,sizeof(cmd),"AT+CMQTTSUB=0,%u,%u",len,(unsigned int)qos);
    if (!SerialPort_Write(m->serial,(const uint8_t *)cmd,(uint16_t)strlen(cmd)) ||
        !SerialPort_Write(m->serial,(const uint8_t *)"\r\n",2u)) return false;
    if (!wait_text(m,">",response,sizeof(response),5000u)) return false;
    if (!SerialPort_Write(m->serial,(const uint8_t *)topic,len)) return false;
    if (!wait_text(m,"OK",response,sizeof(response),10000u)) return false;
    m->mqtt_sub_ok=false;
    uint32_t start=HAL_GetTick();
    while ((HAL_GetTick()-start)<10000u) {
        SIM7600_Poll(m);
        if (m->mqtt_sub_ok) return true;
        HAL_Delay(2u);
    }
    /* Some modem firmware versions return OK without a separate SUB URC. */
    return true;
}


void SIM7600_MQTTDisconnect(sim7600_t *m)
{
    if (!m || !m->serial) return;
    (void)at_command(m,"AT+CMQTTDISC=0,30","OK",5000u);
    (void)at_command(m,"AT+CMQTTREL=0","OK",3000u);
    (void)at_command(m,"AT+CMQTTSTOP","OK",5000u);
    m->mqtt_connected=false; m->mqtt_pub_ok=false; m->mqtt_sub_ok=false;
}

void SIM7600_Poll(sim7600_t *m)
{
    if (!m || !m->serial) return;
    uint8_t c;
    while (SerialPort_ReadByte(m->serial,&c,0u)) parser_feed(m,c);
}

bool SIM7600_MQTTIsConnected(const sim7600_t *m) { return m && m->mqtt_connected; }

bool SIM7600_SMS_Send(sim7600_t *m, const char *number, const char *message)
{
    char cmd[96], response[512];
    if (!m || !number || !message) return false;
    if (!at_command(m,"AT+CMGF=1","OK",3000u)) return false;
    (void)snprintf(cmd,sizeof(cmd),"AT+CMGS=\"%s\"",number);
    if (!SerialPort_Write(m->serial,(const uint8_t *)cmd,(uint16_t)strlen(cmd)) ||
        !SerialPort_Write(m->serial,(const uint8_t *)"\r\n",2u)) return false;
    if (!wait_text(m,">",response,sizeof(response),10000u)) return false;
    if (!SerialPort_Write(m->serial,(const uint8_t *)message,(uint16_t)strlen(message))) return false;
    uint8_t ctrl_z=0x1Au;
    if (!SerialPort_Write(m->serial,&ctrl_z,1u)) return false;
    return wait_text(m,"+CMGS:",response,sizeof(response),60000u);
}

bool SIM7600_SMS_ReadUnread(sim7600_t *m, char *out, size_t out_size)
{
    if (!m || !out || out_size<8u) return false;
    if (!at_command(m,"AT+CMGF=1","OK",3000u)) return false;
    char cmd[]="AT+CMGL=\"REC UNREAD\"";
    if (!SerialPort_Write(m->serial,(const uint8_t *)cmd,(uint16_t)strlen(cmd)) ||
        !SerialPort_Write(m->serial,(const uint8_t *)"\r\n",2u)) return false;
    return wait_text(m,"OK",out,out_size,15000u);
}
