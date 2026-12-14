#ifndef WIFI_H
#define WIFI_H
#include "serial_port.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {serial_port_t*serial;} wifi_t;
void WIFI_Init(wifi_t*,serial_port_t*);
bool WIFI_SendCommand(wifi_t*,const char*,const char*,char*,size_t,uint32_t);
bool WIFI_JoinAP(wifi_t*,const char*,const char*,uint32_t);
bool WIFI_GetIP(wifi_t*,char*,size_t);
#endif
