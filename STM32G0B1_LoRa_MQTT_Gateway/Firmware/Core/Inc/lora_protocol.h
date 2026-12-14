#ifndef LORA_PROTOCOL_H
#define LORA_PROTOCOL_H
#include <stdbool.h>
#include <stdint.h>

#define LORA_FRAME_MAGIC1 0xA5u
#define LORA_FRAME_MAGIC2 0x5Au
#define LORA_FRAME_VERSION 1u
#define LORA_FRAME_HEADER_SIZE 9u
#define LORA_FRAME_OVERHEAD 11u
#define LORA_FRAME_MAX_DATA 220u

typedef enum {
    LORA_MSG_POLL = 1u,
    LORA_MSG_TELEMETRY = 2u,
    LORA_MSG_COMMAND = 3u,
    LORA_MSG_ACK = 4u
} lora_message_type_t;

typedef struct {
    uint8_t type;
    uint8_t source;
    uint8_t destination;
    uint16_t sequence;
    uint8_t payload_len;
    uint8_t payload[LORA_FRAME_MAX_DATA];
} lora_frame_t;

typedef struct {
    int16_t temperature_centi_c;
    uint16_t humidity_centi_pct;
    uint16_t battery_mv;
    uint16_t sample_counter;
    uint8_t flags;
} lora_telemetry_t;

typedef struct {
    uint16_t command_id;
    uint8_t command;
    int16_t value;
} lora_command_t;

typedef struct {
    uint16_t command_id;
    uint8_t status;
} lora_ack_t;

uint16_t Lora_CRC16(const uint8_t *data, uint16_t len);
bool LoraFrame_Encode(const lora_frame_t *frame, uint8_t *out, uint8_t capacity, uint8_t *out_len);
bool LoraFrame_Decode(const uint8_t *data, uint8_t len, lora_frame_t *frame);
void LoraTelemetry_Encode(const lora_telemetry_t *t, uint8_t out[9]);
bool LoraTelemetry_Decode(const uint8_t *in, uint8_t len, lora_telemetry_t *t);
void LoraCommand_Encode(const lora_command_t *c, uint8_t out[5]);
bool LoraCommand_Decode(const uint8_t *in, uint8_t len, lora_command_t *c);
#endif
