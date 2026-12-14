#include "sx1276.h"
#include "app_config.h"
#include <stddef.h>

#define REG_FIFO                 0x00u
#define REG_OP_MODE              0x01u
#define REG_FRF_MSB              0x06u
#define REG_PA_CONFIG            0x09u
#define REG_FIFO_ADDR_PTR        0x0Du
#define REG_FIFO_TX_BASE_ADDR    0x0Eu
#define REG_FIFO_RX_BASE_ADDR    0x0Fu
#define REG_FIFO_RX_CURRENT_ADDR 0x10u
#define REG_IRQ_FLAGS            0x12u
#define REG_RX_NB_BYTES          0x13u
#define REG_MODEM_CONFIG1        0x1Du
#define REG_MODEM_CONFIG2        0x1Eu
#define REG_PREAMBLE_MSB         0x20u
#define REG_PREAMBLE_LSB         0x21u
#define REG_PAYLOAD_LENGTH       0x22u
#define REG_MODEM_CONFIG3        0x26u
#define REG_SYNC_WORD            0x39u
#define REG_VERSION              0x42u
#define MODE_LONG_RANGE          0x80u
#define MODE_SLEEP               0x00u
#define MODE_STANDBY             0x01u
#define MODE_TX                  0x03u
#define MODE_RX_CONTINUOUS       0x05u
#define IRQ_RX_DONE              0x40u
#define IRQ_TX_DONE              0x08u
#define IRQ_CRC_ERROR            0x20u

static void cs(sx1276_t *r, GPIO_PinState s)
{ HAL_GPIO_WritePin(r->nss_port, r->nss_pin, s); }

uint8_t SX1276_ReadRegister(sx1276_t *r, uint8_t address)
{
    uint8_t tx[2] = { (uint8_t)(address & 0x7Fu), 0x00u }, rx[2] = {0};
    cs(r, GPIO_PIN_RESET);
    (void)HAL_SPI_TransmitReceive(r->hspi, tx, rx, 2u, 100u);
    cs(r, GPIO_PIN_SET);
    return rx[1];
}

void SX1276_WriteRegister(sx1276_t *r, uint8_t address, uint8_t value)
{
    uint8_t tx[2] = { (uint8_t)(address | 0x80u), value };
    cs(r, GPIO_PIN_RESET);
    (void)HAL_SPI_Transmit(r->hspi, tx, 2u, 100u);
    cs(r, GPIO_PIN_SET);
}

static void burst_write(sx1276_t *r, uint8_t address, const uint8_t *d, uint8_t n)
{
    cs(r, GPIO_PIN_RESET);
    uint8_t a = (uint8_t)(address | 0x80u);
    (void)HAL_SPI_Transmit(r->hspi, &a, 1u, 100u);
    (void)HAL_SPI_Transmit(r->hspi, (uint8_t *)d, n, 500u);
    cs(r, GPIO_PIN_SET);
}

static void burst_read(sx1276_t *r, uint8_t address, uint8_t *d, uint8_t n)
{
    cs(r, GPIO_PIN_RESET);
    uint8_t a = (uint8_t)(address & 0x7Fu), dummy[1] = {0}, first[1] = {0};
    (void)HAL_SPI_TransmitReceive(r->hspi, &a, first, 1u, 100u);
    for (uint8_t i = 0; i < n; ++i)
        (void)HAL_SPI_TransmitReceive(r->hspi, dummy, &d[i], 1u, 100u);
    cs(r, GPIO_PIN_SET);
}

static void set_mode(sx1276_t *r, uint8_t mode)
{
    SX1276_WriteRegister(r, REG_OP_MODE, (uint8_t)(MODE_LONG_RANGE | mode));
}

bool SX1276_Init(sx1276_t *r)
{
    if ((r == NULL) || (r->hspi == NULL) || (r->nss_port == NULL)) return false;
    HAL_GPIO_WritePin(r->nss_port, r->nss_pin, GPIO_PIN_SET);
    if (r->reset_port != NULL) {
        HAL_GPIO_WritePin(r->reset_port, r->reset_pin, GPIO_PIN_RESET);
        HAL_Delay(2u);
        HAL_GPIO_WritePin(r->reset_port, r->reset_pin, GPIO_PIN_SET);
        HAL_Delay(10u);
    }
    if (SX1276_ReadRegister(r, REG_VERSION) == 0x00u) return false;
    set_mode(r, MODE_SLEEP);
    HAL_Delay(10u);
    set_mode(r, MODE_STANDBY);

    uint64_t frf = ((uint64_t)r->frequency_hz << 19) / 32000000ULL;
    SX1276_WriteRegister(r, REG_FRF_MSB, (uint8_t)(frf >> 16));
    SX1276_WriteRegister(r, REG_FRF_MSB + 1u, (uint8_t)(frf >> 8));
    SX1276_WriteRegister(r, REG_FRF_MSB + 2u, (uint8_t)frf);

    /* PA_BOOST output. Choose power/antenna to meet the local ERP/EIRP rules. */
    uint8_t p = (r->tx_power_dbm < 2u) ? 2u : r->tx_power_dbm;
    if (p > 17u) p = 17u;
    SX1276_WriteRegister(r, REG_PA_CONFIG, (uint8_t)(0x80u | (p - 2u)));
    SX1276_WriteRegister(r, REG_FIFO_TX_BASE_ADDR, 0x00u);
    SX1276_WriteRegister(r, REG_FIFO_RX_BASE_ADDR, 0x00u);
    SX1276_WriteRegister(r, REG_MODEM_CONFIG1,
        (uint8_t)((r->bandwidth_code << 4) | (r->coding_rate_code << 1)));
    SX1276_WriteRegister(r, REG_MODEM_CONFIG2,
        (uint8_t)((r->spreading_factor << 4) | 0x04u)); /* CRC on */
    SX1276_WriteRegister(r, REG_MODEM_CONFIG3, 0x04u); /* AGC auto */
    SX1276_WriteRegister(r, REG_PREAMBLE_MSB, (uint8_t)(r->preamble_len >> 8));
    SX1276_WriteRegister(r, REG_PREAMBLE_LSB, (uint8_t)r->preamble_len);
    SX1276_WriteRegister(r, REG_SYNC_WORD, r->sync_word);
    SX1276_WriteRegister(r, REG_IRQ_FLAGS, 0xFFu);
    set_mode(r, MODE_STANDBY);
    return true;
}

bool SX1276_Send(sx1276_t *r, const uint8_t *data, uint8_t len, uint32_t timeout_ms)
{
    if (!r || !data || len == 0u) return false;
    set_mode(r, MODE_STANDBY);
    SX1276_WriteRegister(r, REG_IRQ_FLAGS, 0xFFu);
    SX1276_WriteRegister(r, REG_FIFO_ADDR_PTR, 0x00u);
    burst_write(r, REG_FIFO, data, len);
    SX1276_WriteRegister(r, REG_PAYLOAD_LENGTH, len);
    set_mode(r, MODE_TX);
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < timeout_ms) {
        if (SX1276_ReadRegister(r, REG_IRQ_FLAGS) & IRQ_TX_DONE) {
            SX1276_WriteRegister(r, REG_IRQ_FLAGS, IRQ_TX_DONE);
            set_mode(r, MODE_STANDBY);
            return true;
        }
    }
    set_mode(r, MODE_STANDBY);
    return false;
}

bool SX1276_Receive(sx1276_t *r, uint8_t *data, uint8_t *len,
                   uint8_t capacity, int16_t *rssi_dbm, uint32_t timeout_ms)
{
    if (!r || !data || !len) return false;
    *len = 0u;
    SX1276_WriteRegister(r, REG_IRQ_FLAGS, 0xFFu);
    set_mode(r, MODE_RX_CONTINUOUS);
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < timeout_ms) {
        uint8_t irq = SX1276_ReadRegister(r, REG_IRQ_FLAGS);
        if (irq & IRQ_CRC_ERROR) {
            SX1276_WriteRegister(r, REG_IRQ_FLAGS, 0xFFu);
            set_mode(r, MODE_STANDBY);
            return false;
        }
        if (irq & IRQ_RX_DONE) {
            uint8_t n = SX1276_ReadRegister(r, REG_RX_NB_BYTES);
            uint8_t addr = SX1276_ReadRegister(r, REG_FIFO_RX_CURRENT_ADDR);
            if (n > capacity) n = capacity;
            SX1276_WriteRegister(r, REG_FIFO_ADDR_PTR, addr);
            burst_read(r, REG_FIFO, data, n);
            *len = n;
            if (rssi_dbm) *rssi_dbm = (int16_t)SX1276_ReadRegister(r, 0x1Au) - 157;
            SX1276_WriteRegister(r, REG_IRQ_FLAGS, 0xFFu);
            set_mode(r, MODE_STANDBY);
            return true;
        }
    }
    set_mode(r, MODE_STANDBY);
    return false;
}
