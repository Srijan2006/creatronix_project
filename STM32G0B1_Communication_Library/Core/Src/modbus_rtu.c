#include "modbus_rtu.h"
#include <string.h>

uint16_t ModbusRTU_CRC16(const uint8_t *d, uint16_t n)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i=0; i<n; i++) {
        crc ^= d[i];
        for (uint8_t b=0; b<8; b++)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0xA001) : (uint16_t)(crc >> 1);
    }
    return crc;
}
static uint16_t be16(const uint8_t *p) { return (uint16_t)((p[0]<<8) | p[1]); }
static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }

static void reply(modbus_rtu_t *mb, uint8_t *f, uint16_t n)
{
    uint16_t crc = ModbusRTU_CRC16(f,n);
    f[n++] = (uint8_t)crc; f[n++] = (uint8_t)(crc>>8);
    (void)Serial_Write(mb->serial,f,n);
}
static void exception(modbus_rtu_t *mb, uint8_t fn, uint8_t ex)
{
    uint8_t r[3] = {mb->address,(uint8_t)(fn|0x80),ex}; reply(mb,r,3);
}
void ModbusRTU_Init(modbus_rtu_t *mb, serial_port_t *s, uint8_t addr)
{
    memset(mb,0,sizeof(*mb)); mb->serial=s; mb->address=addr;
    mb->interchar_timeout_ms=5;
}

/* Polling server: reads first byte with a finite timeout, then collects until a quiet gap.
   Use UART DMA/Receive-to-Idle for high-throughput or strict timing applications. */
void ModbusRTU_Poll(modbus_rtu_t *mb)
{
    if (!mb || !mb->serial || !mb->serial->huart) return;
    uint8_t *f=mb->rx;
    if (!Serial_Read(mb->serial,f,1,1)) return;
    uint16_t n=1;
    uint32_t last=HAL_GetTick();
    while (n<MB_MAX_ADU && (HAL_GetTick()-last)<mb->interchar_timeout_ms) {
        uint8_t c;
        if (Serial_Read(mb->serial,&c,1,1)) { f[n++]=c; last=HAL_GetTick(); }
    }
    if (n<4) return;
    uint16_t got=(uint16_t)(f[n-2] | (f[n-1]<<8));
    if (ModbusRTU_CRC16(f,n-2)!=got) return;
    if (f[0]!=mb->address && f[0]!=0) return;
    uint8_t fn=f[1], out[MB_MAX_ADU]; uint16_t start,qty;
    bool broadcast=(f[0]==0);
    if (fn==1 || fn==2 || fn==3 || fn==4) {
        if (n!=8) { if(!broadcast) exception(mb,fn,3); return; }
        start=be16(&f[2]); qty=be16(&f[4]);
        uint16_t max=(fn<=2)?MB_COIL_COUNT:MB_HREG_COUNT;
        if (!qty || qty>((fn<=2)?200:125) || start+qty>max) { if(!broadcast) exception(mb,fn,2); return; }
        uint16_t bytes=(fn<=2)?(uint16_t)((qty+7)/8):(uint16_t)(qty*2);
        out[0]=mb->address; out[1]=fn; out[2]=(uint8_t)bytes;
        if (fn<=2) {
            uint16_t *src=(fn==1)?mb->coils:mb->discrete;
            memset(&out[3],0,bytes);
            for(uint16_t i=0;i<qty;i++) if(src[start+i]) out[3+i/8]|=(uint8_t)(1u<<(i%8));
        } else {
            uint16_t *src=(fn==3)?mb->holding:mb->input;
            for(uint16_t i=0;i<qty;i++) put16(&out[3+2*i],src[start+i]);
        }
        if(!broadcast) reply(mb,out,(uint16_t)(3+bytes));
    } else if (fn==5 || fn==6) {
        if(n!=8) { if(!broadcast) exception(mb,fn,3); return; }
        start=be16(&f[2]); uint16_t val=be16(&f[4]);
        if(fn==5) {
            if(start>=MB_COIL_COUNT || (val!=0x0000 && val!=0xFF00)) { if(!broadcast) exception(mb,fn,2); return; }
            mb->coils[start]=(val==0xFF00);
        } else {
            if(start>=MB_HREG_COUNT) { if(!broadcast) exception(mb,fn,2); return; }
            mb->holding[start]=val;
        }
        if(!broadcast) reply(mb,f,6);
    } else if (fn==15 || fn==16) {
        if(n<9) { if(!broadcast) exception(mb,fn,3); return; }
        start=be16(&f[2]); qty=be16(&f[4]);
        uint8_t bc=f[6];
        if(fn==15) {
            if(!qty || qty>196 || start+qty>MB_COIL_COUNT || bc!=(qty+7)/8 || n!=(uint16_t)(9+bc)) { if(!broadcast) exception(mb,fn,3); return; }
            for(uint16_t i=0;i<qty;i++) mb->coils[start+i]=(f[7+i/8]>>(i%8))&1;
        } else {
            if(!qty || qty>123 || start+qty>MB_HREG_COUNT || bc!=qty*2 || n!=(uint16_t)(9+bc)) { if(!broadcast) exception(mb,fn,3); return; }
            for(uint16_t i=0;i<qty;i++) mb->holding[start+i]=be16(&f[7+2*i]);
        }
        if(!broadcast) { memcpy(out,f,6); reply(mb,out,6); }
    } else if(!broadcast) exception(mb,fn,1);
}
