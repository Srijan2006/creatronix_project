#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H
#include "stm32g0xx_hal.h"
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef struct {
    UART_HandleTypeDef *huart;
    GPIO_TypeDef *direction_port; /* NULL for ordinary UART */
    uint16_t direction_pin;       /* RS485 DE and /RE commonly tied together */
    uint32_t tx_timeout_ms;
    uint32_t rx_timeout_ms;
} serial_port_t;

bool SerialPort_Write(serial_port_t *port, const uint8_t *data, uint16_t len);
bool SerialPort_ReadByte(serial_port_t *port, uint8_t *byte, uint32_t timeout_ms);
void SerialPort_SetTransmit(serial_port_t *port);
void SerialPort_SetReceive(serial_port_t *port);
#endif
