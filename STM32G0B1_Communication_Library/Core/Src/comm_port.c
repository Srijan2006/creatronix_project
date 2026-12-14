#include "comm_port.h"

bool Serial_Write(serial_port_t *p, const uint8_t *data, uint16_t len)
{
    if (!p || !p->huart || !data || !len) return false;
    Serial_RS485Transmit(p);
    HAL_StatusTypeDef s = HAL_UART_Transmit(p->huart, (uint8_t *)data, len,
                                            p->tx_timeout_ms ? p->tx_timeout_ms : 1000);
    while (__HAL_UART_GET_FLAG(p->huart, UART_FLAG_TC) == RESET) { }
    Serial_RS485Receive(p);
    return s == HAL_OK;
}

bool Serial_Read(serial_port_t *p, uint8_t *data, uint16_t len, uint32_t timeout)
{
    if (!p || !p->huart || !data || !len) return false;
    return HAL_UART_Receive(p->huart, data, len, timeout) == HAL_OK;
}

void Serial_RS485Transmit(serial_port_t *p)
{
    if (p && p->de_port) HAL_GPIO_WritePin(p->de_port, p->de_pin, GPIO_PIN_SET);
}

void Serial_RS485Receive(serial_port_t *p)
{
    if (p && p->de_port) HAL_GPIO_WritePin(p->de_port, p->de_pin, GPIO_PIN_RESET);
}
