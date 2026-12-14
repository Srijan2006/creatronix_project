#ifndef SX1276_H
#define SX1276_H
#include "stm32g0xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *nss_port;
    uint16_t nss_pin;
    GPIO_TypeDef *reset_port;
    uint16_t reset_pin;
    uint32_t frequency_hz;
    uint8_t spreading_factor;
    uint8_t bandwidth_code;
    uint8_t coding_rate_code;
    uint8_t sync_word;
    uint8_t tx_power_dbm;
    uint16_t preamble_len;
} sx1276_t;

bool SX1276_Init(sx1276_t *radio);
bool SX1276_Send(sx1276_t *radio, const uint8_t *data, uint8_t len, uint32_t timeout_ms);
bool SX1276_Receive(sx1276_t *radio, uint8_t *data, uint8_t *len,
                   uint8_t capacity, int16_t *rssi_dbm, uint32_t timeout_ms);
uint8_t SX1276_ReadRegister(sx1276_t *radio, uint8_t address);
void SX1276_WriteRegister(sx1276_t *radio, uint8_t address, uint8_t value);
#endif
