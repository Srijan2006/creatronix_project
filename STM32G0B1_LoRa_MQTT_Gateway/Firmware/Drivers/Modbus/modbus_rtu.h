#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H
#include "serial_port.h"
#include <stdbool.h>
#include <stdint.h>
#define MB_COILS 128u
#define MB_DISCRETE_INPUTS 128u
#define MB_HOLDING_REGISTERS 128u
#define MB_INPUT_REGISTERS 128u
#define MB_ADU_MAX 256u

typedef struct {
    serial_port_t *serial;
    uint8_t address;
    uint32_t inter_frame_timeout_ms;
    uint16_t coils[MB_COILS];
    uint16_t discrete_inputs[MB_DISCRETE_INPUTS];
    uint16_t holding_registers[MB_HOLDING_REGISTERS];
    uint16_t input_registers[MB_INPUT_REGISTERS];
    uint8_t rx[MB_ADU_MAX];
} modbus_rtu_server_t;

void ModbusRTU_Init(modbus_rtu_server_t *mb, serial_port_t *serial, uint8_t address);
void ModbusRTU_Poll(modbus_rtu_server_t *mb);
uint16_t ModbusRTU_CRC16(const uint8_t *data, uint16_t length);
/* Blocking Modbus client/master helpers for FC03/FC04 and FC05/FC06. */
bool ModbusRTU_MasterReadRegisters(serial_port_t *serial, uint8_t slave_address,
                                   uint8_t function_code, uint16_t start,
                                   uint16_t quantity, uint16_t *values,
                                   uint32_t timeout_ms);
bool ModbusRTU_MasterWriteSingle(serial_port_t *serial, uint8_t slave_address,
                                 uint8_t function_code, uint16_t address,
                                 uint16_t value, uint32_t timeout_ms);
#endif
