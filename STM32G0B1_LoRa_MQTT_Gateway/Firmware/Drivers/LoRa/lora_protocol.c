#include "lora_protocol.h"
#include <string.h>

uint16_t Lora_CRC16(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFu;
    for (uint16_t i = 0u; i < len; ++i) {
        crc ^= data[i];
        for (uint8_t b = 0u; b < 8u; ++b)
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
    }
    return crc;
}

bool LoraFrame_Encode(const lora_frame_t *f, uint8_t *out, uint8_t capacity, uint8_t *out_len)
{
    if (!f || !out || !out_len || f->payload_len > LORA_FRAME_MAX_DATA) return false;
    uint16_t total = (uint16_t)LORA_FRAME_OVERHEAD + f->payload_len;
    if (total > capacity) return false;
    out[0] = LORA_FRAME_MAGIC1; out[1] = LORA_FRAME_MAGIC2;
    out[2] = LORA_FRAME_VERSION; out[3] = f->type;
    out[4] = f->source; out[5] = f->destination;
    out[6] = (uint8_t)(f->sequence & 0xFFu);
    out[7] = (uint8_t)(f->sequence >> 8);
    out[8] = f->payload_len;
    if (f->payload_len) memcpy(&out[9], f->payload, f->payload_len);
    uint16_t crc = Lora_CRC16(out, (uint16_t)(9u + f->payload_len));
    out[9u + f->payload_len] = (uint8_t)crc;
    out[10u + f->payload_len] = (uint8_t)(crc >> 8);
    *out_len = (uint8_t)total;
    return true;
}

bool LoraFrame_Decode(const uint8_t *d, uint8_t n, lora_frame_t *f)
{
    if (!d || !f || n < LORA_FRAME_OVERHEAD) return false;
    if (d[0] != LORA_FRAME_MAGIC1 || d[1] != LORA_FRAME_MAGIC2 || d[2] != LORA_FRAME_VERSION) return false;
    uint8_t plen = d[8];
    if (plen > LORA_FRAME_MAX_DATA || n != (uint8_t)(LORA_FRAME_OVERHEAD + plen)) return false;
    uint16_t got = (uint16_t)d[9u + plen] | ((uint16_t)d[10u + plen] << 8);
    if (Lora_CRC16(d, (uint16_t)(9u + plen)) != got) return false;
    f->type = d[3]; f->source = d[4]; f->destination = d[5];
    f->sequence = (uint16_t)d[6] | ((uint16_t)d[7] << 8); f->payload_len = plen;
    if (plen) memcpy(f->payload, &d[9], plen);
    return true;
}

void LoraTelemetry_Encode(const lora_telemetry_t *t, uint8_t o[9])
{
    o[0]=(uint8_t)t->temperature_centi_c; o[1]=(uint8_t)((uint16_t)t->temperature_centi_c >> 8);
    o[2]=(uint8_t)t->humidity_centi_pct; o[3]=(uint8_t)(t->humidity_centi_pct >> 8);
    o[4]=(uint8_t)t->battery_mv; o[5]=(uint8_t)(t->battery_mv >> 8);
    o[6]=(uint8_t)t->sample_counter; o[7]=(uint8_t)(t->sample_counter >> 8); o[8]=t->flags;
}

bool LoraTelemetry_Decode(const uint8_t *i, uint8_t n, lora_telemetry_t *t)
{
    if (!i || !t || n != 9u) return false;
    t->temperature_centi_c=(int16_t)((uint16_t)i[0] | ((uint16_t)i[1] << 8));
    t->humidity_centi_pct=(uint16_t)i[2] | ((uint16_t)i[3] << 8);
    t->battery_mv=(uint16_t)i[4] | ((uint16_t)i[5] << 8);
    t->sample_counter=(uint16_t)i[6] | ((uint16_t)i[7] << 8); t->flags=i[8];
    return true;
}

void LoraCommand_Encode(const lora_command_t *c, uint8_t o[5])
{
    o[0]=(uint8_t)c->command_id; o[1]=(uint8_t)(c->command_id >> 8);
    o[2]=c->command; o[3]=(uint8_t)c->value; o[4]=(uint8_t)((uint16_t)c->value >> 8);
}

bool LoraCommand_Decode(const uint8_t *i, uint8_t n, lora_command_t *c)
{
    if (!i || !c || n != 5u) return false;
    c->command_id=(uint16_t)i[0] | ((uint16_t)i[1] << 8); c->command=i[2];
    c->value=(int16_t)((uint16_t)i[3] | ((uint16_t)i[4] << 8));
    return true;
}
