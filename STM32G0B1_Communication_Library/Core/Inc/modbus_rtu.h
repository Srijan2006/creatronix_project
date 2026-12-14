#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H
#include "comm_port.h"

#define MB_COIL_COUNT       128u
#define MB_DISC_COUNT       128u
#define MB_HREG_COUNT       128u
#define MB_IREG_COUNT       128u
#define MB_MAX_ADU          256u

typedef struct {
    serial_port_t *serial;
    uint8_t address;
    uint32_t interchar_timeout_ms; /* configure from baud rate; conservative default */
    uint8_t rx[MB_MAX_ADU];
    uint16_t coils[MB_COIL_COUNT];       /* values are 0 or 1 */
    uint16_t discrete[MB_DISC_COUNT];   /* values are 0 or 1 */
    uint16_t holding[MB_HREG_COUNT];
    uint16_t input[MB_IREG_COUNT];
} modbus_rtu_t;

void ModbusRTU_Init(modbus_rtu_t *mb, serial_port_t *serial, uint8_t address);
void ModbusRTU_Poll(modbus_rtu_t *mb);
uint16_t ModbusRTU_CRC16(const uint8_t *data, uint16_t len);
#endif
