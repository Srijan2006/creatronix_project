#ifndef COMMUNICATION_MANAGER_H
#define COMMUNICATION_MANAGER_H
#include "sim7600.h"
#include "wifi.h"
#include <stdbool.h>
typedef enum {COMM_NONE=0,COMM_CELLULAR,COMM_WIFI} comm_link_t;
typedef struct {sim7600_t*cellular;wifi_t*wifi;comm_link_t active;bool connected;} communication_manager_t;
void CommunicationManager_Init(communication_manager_t*,sim7600_t*,wifi_t*);
bool CommunicationManager_Select(communication_manager_t*,comm_link_t);
bool CommunicationManager_IsConnected(const communication_manager_t*);
#endif
