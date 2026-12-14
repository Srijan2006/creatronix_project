#include "communication_manager.h"
#include <string.h>
void CommunicationManager_Init(communication_manager_t*m,sim7600_t*c,wifi_t*w){if(m){memset(m,0,sizeof(*m));m->cellular=c;m->wifi=w;}}
bool CommunicationManager_Select(communication_manager_t*m,comm_link_t l){if(!m)return false;if(l==COMM_CELLULAR&&!m->cellular)return false;if(l==COMM_WIFI&&!m->wifi)return false;if(l>COMM_WIFI)return false;m->active=l;m->connected=l!=COMM_NONE;return true;}
bool CommunicationManager_IsConnected(const communication_manager_t*m){return m&&m->connected;}
