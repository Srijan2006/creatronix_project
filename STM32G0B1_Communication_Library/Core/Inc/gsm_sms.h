#ifndef GSM_SMS_H
#define GSM_SMS_H
#include "comm_port.h"
#define GSM_LINE_MAX 256
typedef struct {
    serial_port_t *serial;
    char line[GSM_LINE_MAX];
} gsm_modem_t;

void GSM_Init(gsm_modem_t *g, serial_port_t *serial);
bool GSM_SendAT(gsm_modem_t *g, const char *cmd, const char *expected,
                char *response, size_t response_size, uint32_t timeout_ms);
bool SMS_Send(gsm_modem_t *g, const char *number, const char *message);
bool SMS_Read(gsm_modem_t *g, uint8_t index, char *response, size_t response_size);
bool SMS_Delete(gsm_modem_t *g, uint8_t index);
#endif
