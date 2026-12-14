#ifndef BLUETOOTH_H
#define BLUETOOTH_H
#include "serial_port.h"
#include <stdbool.h>
#include <stdint.h>
typedef struct {serial_port_t*serial;} bluetooth_t;
void Bluetooth_Init(bluetooth_t*,serial_port_t*);
bool Bluetooth_Send(bluetooth_t*,const uint8_t*,uint16_t);
bool Bluetooth_Receive(bluetooth_t*,uint8_t*,uint16_t,uint32_t,uint16_t*);
bool Bluetooth_SendAT(bluetooth_t*,const char*,const char*,uint32_t);
#endif
