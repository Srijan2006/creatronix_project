#include "packet_handler.h"
#include <string.h>
#define HDR 8u
uint16_t PacketHandler_CRC16(const uint8_t*d,size_t n){uint16_t c=0xFFFF;for(size_t i=0;i<n;i++){c^=d[i];for(int b=0;b<8;b++)c=(c&1)?(uint16_t)((c>>1)^0xA001):(uint16_t)(c>>1);}return c;}
bool PacketHandler_Encode(const app_packet_t*p,uint8_t*o,size_t cap,size_t*w){if(!p||!o||!w||p->length>APP_PACKET_MAX||cap<HDR+p->length+2)return false;o[0]=p->version;o[1]=p->type;o[2]=p->source;o[3]=p->destination;o[4]=p->sequence>>8;o[5]=p->sequence;o[6]=p->length>>8;o[7]=p->length;memcpy(o+HDR,p->payload,p->length);uint16_t c=PacketHandler_CRC16(o,HDR+p->length);o[HDR+p->length]=c;o[HDR+p->length+1]=c>>8;*w=HDR+p->length+2;return true;}
bool PacketHandler_Decode(const uint8_t*d,size_t n,app_packet_t*p){if(!d||!p||n<HDR+2)return false;uint16_t l=(uint16_t)((d[6]<<8)|d[7]);if(l>APP_PACKET_MAX||n!=HDR+l+2)return false;uint16_t c=(uint16_t)(d[n-2]|(d[n-1]<<8));if(PacketHandler_CRC16(d,n-2)!=c)return false;p->version=d[0];p->type=d[1];p->source=d[2];p->destination=d[3];p->sequence=(uint16_t)((d[4]<<8)|d[5]);p->length=l;memcpy(p->payload,d+HDR,l);return true;}
