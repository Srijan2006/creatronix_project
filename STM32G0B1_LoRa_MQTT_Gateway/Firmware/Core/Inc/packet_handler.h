#ifndef PACKET_HANDLER_H
#define PACKET_HANDLER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define APP_PACKET_MAX 240u
typedef struct {uint8_t version,type,source,destination;uint16_t sequence,length;uint8_t payload[APP_PACKET_MAX];} app_packet_t;
bool PacketHandler_Encode(const app_packet_t*,uint8_t*,size_t,size_t*);
bool PacketHandler_Decode(const uint8_t*,size_t,app_packet_t*);
uint16_t PacketHandler_CRC16(const uint8_t*,size_t);
#endif
