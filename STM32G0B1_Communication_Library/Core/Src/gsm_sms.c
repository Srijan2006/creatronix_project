#include "gsm_sms.h"
#include <string.h>
#include <stdio.h>

void GSM_Init(gsm_modem_t *g, serial_port_t *s) { memset(g,0,sizeof(*g)); g->serial=s; }

bool GSM_SendAT(gsm_modem_t *g, const char *cmd, const char *expected,
                char *response, size_t cap, uint32_t timeout)
{
    if(!g || !g->serial || !cmd) return false;
    char tx[320]; int n=snprintf(tx,sizeof(tx),"%s\r\n",cmd);
    if(n<=0 || n>=(int)sizeof(tx) || !Serial_Write(g->serial,(uint8_t*)tx,(uint16_t)n)) return false;
    size_t used=0; uint32_t start=HAL_GetTick();
    while(HAL_GetTick()-start<timeout && used+1<cap) {
        uint8_t c;
        if(Serial_Read(g->serial,&c,1,20)) {
            response[used++]=(char)c; response[used]='\0';
            if(expected && strstr(response,expected)) return true;
            if(strstr(response,"ERROR")) return false;
        }
    }
    return expected ? (response && strstr(response,expected)!=NULL) : true;
}

bool SMS_Send(gsm_modem_t *g,const char *number,const char *message)
{
    char r[512],cmd[96];
    if(!GSM_SendAT(g,"AT","OK",r,sizeof(r),2000)) return false;
    if(!GSM_SendAT(g,"AT+CMGF=1","OK",r,sizeof(r),2000)) return false;
    snprintf(cmd,sizeof(cmd),"AT+CMGS=\"%s\"",number);
    if(!GSM_SendAT(g,cmd,">",r,sizeof(r),5000)) return false;
    size_t m=strlen(message);
    if(!Serial_Write(g->serial,(const uint8_t*)message,(uint16_t)m)) return false;
    uint8_t ctrlz=0x1A;
    if(!Serial_Write(g->serial,&ctrlz,1)) return false;
    return GSM_SendAT(g,"","OK",r,sizeof(r),60000);
}
bool SMS_Read(gsm_modem_t *g,uint8_t index,char *r,size_t cap)
{
    char cmd[32]; snprintf(cmd,sizeof(cmd),"AT+CMGR=%u",index);
    return GSM_SendAT(g,cmd,"OK",r,cap,10000);
}
bool SMS_Delete(gsm_modem_t *g,uint8_t index)
{
    char r[128],cmd[32]; snprintf(cmd,sizeof(cmd),"AT+CMGD=%u",index);
    return GSM_SendAT(g,cmd,"OK",r,sizeof(r),5000);
}
