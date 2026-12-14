#ifndef COMM_PORT_H
#define COMM_PORT_H
#include "stm32g0xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    UART_HandleTypeDef *huart;
    GPIO_TypeDef *de_port;       /* NULL if not RS485 */
    uint16_t de_pin;
    uint32_t tx_timeout_ms;
    uint32_t rx_timeout_ms;
} serial_port_t;

bool Serial_Write(serial_port_t *p, const uint8_t *data, uint16_t len);
bool Serial_Read(serial_port_t *p, uint8_t *data, uint16_t len, uint32_t timeout);
void Serial_RS485Transmit(serial_port_t *p);
void Serial_RS485Receive(serial_port_t *p);
#endif
