#include "bluetooth.h"
#include <stdio.h>
#include <string.h>
void Bluetooth_Init(bluetooth_t*b,serial_port_t*s){if(b)b->serial=s;}
bool Bluetooth_Send(bluetooth_t*b,const uint8_t*d,uint16_t n){return b&&b->serial&&Serial_Write(b->serial,d,n);}
bool Bluetooth_Receive(bluetooth_t*b,uint8_t*d,uint16_t cap,uint32_t t,uint16_t*got){if(!b||!b->serial||!d||!cap||!got)return false;*got=0;if(!Serial_Read(b->serial,d,1,t))return false;*got=1;while(*got<cap&&Serial_Read(b->serial,d+*got,1,2))(*got)++;return true;}
bool Bluetooth_SendAT(bluetooth_t*b,const char*cmd,const char*ex,uint32_t t){if(!b||!b->serial||!cmd)return false;char tx[160],rx[256];int n=snprintf(tx,sizeof tx,"%s\r\n",cmd);if(n<0||(size_t)n>=sizeof tx||!Serial_Write(b->serial,(uint8_t*)tx,(uint16_t)n))return false;size_t k=0;rx[0]=0;uint32_t st=HAL_GetTick();while(HAL_GetTick()-st<t&&k+1<sizeof rx){uint8_t c;if(Serial_Read(b->serial,&c,1,20)){rx[k++]=(char)c;rx[k]=0;}if(ex&&strstr(rx,ex))return true;if(strstr(rx,"ERROR"))return false;}return ex&&strstr(rx,ex);}
