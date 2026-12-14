#include "serial_port.h"

bool SerialPort_Write(serial_port_t *p, const uint8_t *data, uint16_t len)
{
    if ((p == NULL) || (p->huart == NULL) || (data == NULL) || (len == 0u)) return false;
    SerialPort_SetTransmit(p);
    HAL_StatusTypeDef st = HAL_UART_Transmit(p->huart, (uint8_t *)data, len,
        (p->tx_timeout_ms != 0u) ? p->tx_timeout_ms : 1000u);
    while (__HAL_UART_GET_FLAG(p->huart, UART_FLAG_TC) == RESET) { }
    SerialPort_SetReceive(p);
    return (st == HAL_OK);
}

bool SerialPort_ReadByte(serial_port_t *p, uint8_t *b, uint32_t timeout_ms)
{
    if ((p == NULL) || (p->huart == NULL) || (b == NULL)) return false;
    return HAL_UART_Receive(p->huart, b, 1u, timeout_ms) == HAL_OK;
}

void SerialPort_SetTransmit(serial_port_t *p)
{
    if ((p != NULL) && (p->direction_port != NULL))
        HAL_GPIO_WritePin(p->direction_port, p->direction_pin, GPIO_PIN_SET);
}

void SerialPort_SetReceive(serial_port_t *p)
{
    if ((p != NULL) && (p->direction_port != NULL))
        HAL_GPIO_WritePin(p->direction_port, p->direction_pin, GPIO_PIN_RESET);
}
