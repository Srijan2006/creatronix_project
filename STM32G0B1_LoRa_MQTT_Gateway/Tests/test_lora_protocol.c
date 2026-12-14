#include "lora_protocol.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    lora_frame_t tx={0}, rx={0};
    tx.type=LORA_MSG_TELEMETRY; tx.source=7u; tx.destination=0u; tx.sequence=0x1234u;
    tx.payload_len=4u; tx.payload[0]=0x11u; tx.payload[1]=0x22u; tx.payload[2]=0x33u; tx.payload[3]=0x44u;
    uint8_t raw[250], raw_len=0u;
    assert(LoraFrame_Encode(&tx,raw,sizeof(raw),&raw_len));
    assert(raw_len==15u);
    assert(LoraFrame_Decode(raw,raw_len,&rx));
    assert(rx.type==tx.type && rx.source==tx.source && rx.destination==tx.destination);
    assert(rx.sequence==tx.sequence && rx.payload_len==tx.payload_len);
    assert(memcmp(rx.payload,tx.payload,tx.payload_len)==0);

    raw[10]^=0x01u;
    assert(!LoraFrame_Decode(raw,raw_len,&rx));

    lora_telemetry_t t={.temperature_centi_c=-1234,.humidity_centi_pct=6543u,
        .battery_mv=3875u,.sample_counter=456u,.flags=1u}, decoded={0};
    uint8_t payload[9];
    LoraTelemetry_Encode(&t,payload);
    assert(LoraTelemetry_Decode(payload,sizeof(payload),&decoded));
    assert(decoded.temperature_centi_c==t.temperature_centi_c);
    assert(decoded.humidity_centi_pct==t.humidity_centi_pct);
    assert(decoded.battery_mv==t.battery_mv);
    assert(decoded.sample_counter==t.sample_counter && decoded.flags==t.flags);

    puts("PASS: LoRa frame encode/decode, CRC rejection and telemetry serialization");
    return 0;
}
