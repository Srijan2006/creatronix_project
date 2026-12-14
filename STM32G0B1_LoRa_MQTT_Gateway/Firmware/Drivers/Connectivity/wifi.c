#include "wifi.h"
#include <stdio.h>
#include <string.h>
void WIFI_Init(wifi_t*w,serial_port_t*s){if(w)w->serial=s;}
bool WIFI_SendCommand(wifi_t*w,const char*cmd,const char*ex,char*out,size_t cap,uint32_t t){if(!w||!w->serial||!cmd||!out||cap<2)return false;char tx[320];int n=snprintf(tx,sizeof tx,"%s\r\n",cmd);if(n<0||(size_t)n>=sizeof tx||!Serial_Write(w->serial,(uint8_t*)tx,(uint16_t)n))return false;size_t k=0;out[0]=0;uint32_t st=HAL_GetTick();while(HAL_GetTick()-st<t&&k+1<cap){uint8_t c;if(Serial_Read(w->serial,&c,1,20)){out[k++]=(char)c;out[k]=0;if(ex&&strstr(out,ex))return true;if(strstr(out,"ERROR")||strstr(out,"FAIL"))return false;}}return ex?strstr(out,ex)!=0:true;}
bool WIFI_JoinAP(wifi_t*w,const char*ssid,const char*pwd,uint32_t t){char r[512],c[256];if(!WIFI_SendCommand(w,"AT","OK",r,sizeof r,2000)||!WIFI_SendCommand(w,"AT+CWMODE=1","OK",r,sizeof r,2000))return false;int n=snprintf(c,sizeof c,"AT+CWJAP=\"%s\",\"%s\"",ssid,pwd);return n>0&&(size_t)n<sizeof c&&WIFI_SendCommand(w,c,"OK",r,sizeof r,t);}
bool WIFI_GetIP(wifi_t*w,char*ip,size_t cap){char r[512];if(!ip||!cap||!WIFI_SendCommand(w,"AT+CIFSR","+CIFSR:",r,sizeof r,3000))return false;char*p=strchr(r,'\"');if(!p)return false;char*q=strchr(++p,'\"');if(!q)return false;size_t n=q-p;if(n+1>cap)return false;memcpy(ip,p,n);ip[n]=0;return true;}
