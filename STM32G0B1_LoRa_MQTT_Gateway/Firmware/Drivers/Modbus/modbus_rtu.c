#include "modbus_rtu.h"
#include <string.h>

uint16_t ModbusRTU_CRC16(const uint8_t *data, uint16_t length)
{
    uint16_t crc=0xFFFFu;
    for (uint16_t i=0;i<length;i++) {
        crc^=data[i];
        for (uint8_t b=0;b<8u;b++) crc=(crc&1u)?(uint16_t)((crc>>1)^0xA001u):(uint16_t)(crc>>1);
    }
    return crc;
}
static uint16_t get16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0]<<8)|p[1]; }
static void put16(uint8_t *p,uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
static void send_adu(modbus_rtu_server_t *mb,uint8_t *f,uint16_t n)
{
    uint16_t crc=ModbusRTU_CRC16(f,n); f[n++]=(uint8_t)crc; f[n++]=(uint8_t)(crc>>8);
    (void)SerialPort_Write(mb->serial,f,n);
}
static void exception_reply(modbus_rtu_server_t *mb,uint8_t fn,uint8_t code)
{
    uint8_t f[3]={mb->address,(uint8_t)(fn|0x80u),code}; send_adu(mb,f,3u);
}
void ModbusRTU_Init(modbus_rtu_server_t *mb,serial_port_t *serial,uint8_t address)
{
    memset(mb,0,sizeof(*mb)); mb->serial=serial; mb->address=address; mb->inter_frame_timeout_ms=5u;
}
void ModbusRTU_Poll(modbus_rtu_server_t *mb)
{
    if (!mb || !mb->serial) return;
    uint8_t *f=mb->rx;
    if (!SerialPort_ReadByte(mb->serial,&f[0],1u)) return;
    uint16_t n=1u; uint32_t last=HAL_GetTick();
    while (n<MB_ADU_MAX && (HAL_GetTick()-last)<mb->inter_frame_timeout_ms) {
        uint8_t c;
        if (SerialPort_ReadByte(mb->serial,&c,1u)) { f[n++]=c; last=HAL_GetTick(); }
    }
    if (n<4u) return;
    uint16_t expected=(uint16_t)f[n-2u]|((uint16_t)f[n-1u]<<8);
    if (ModbusRTU_CRC16(f,n-2u)!=expected) return;
    bool broadcast=(f[0]==0u);
    if (f[0]!=mb->address && !broadcast) return;
    uint8_t fn=f[1], out[MB_ADU_MAX]; uint16_t start,qty;
    if (fn==1u || fn==2u || fn==3u || fn==4u) {
        if (n!=8u) { if(!broadcast) exception_reply(mb,fn,3u); return; }
        start=get16(&f[2]); qty=get16(&f[4]);
        uint16_t max=(fn<=2u)?((fn==1u)?MB_COILS:MB_DISCRETE_INPUTS):((fn==3u)?MB_HOLDING_REGISTERS:MB_INPUT_REGISTERS);
        uint16_t qmax=(fn<=2u)?200u:125u;
        if (!qty || qty>qmax || (uint32_t)start+qty>max) { if(!broadcast) exception_reply(mb,fn,2u); return; }
        uint16_t byte_count=(fn<=2u)?(uint16_t)((qty+7u)/8u):(uint16_t)(qty*2u);
        out[0]=mb->address; out[1]=fn; out[2]=(uint8_t)byte_count;
        if (fn<=2u) {
            uint16_t *src=(fn==1u)?mb->coils:mb->discrete_inputs;
            memset(&out[3],0,byte_count);
            for(uint16_t i=0;i<qty;i++) if(src[start+i]) out[3u+i/8u]|=(uint8_t)(1u<<(i%8u));
        } else {
            uint16_t *src=(fn==3u)?mb->holding_registers:mb->input_registers;
            for(uint16_t i=0;i<qty;i++) put16(&out[3u+2u*i],src[start+i]);
        }
        if(!broadcast) send_adu(mb,out,(uint16_t)(3u+byte_count));
    } else if (fn==5u || fn==6u) {
        if (n!=8u) { if(!broadcast) exception_reply(mb,fn,3u); return; }
        start=get16(&f[2]); uint16_t value=get16(&f[4]);
        if (fn==5u) {
            if (start>=MB_COILS || (value!=0x0000u && value!=0xFF00u)) { if(!broadcast) exception_reply(mb,fn,2u); return; }
            mb->coils[start]=(value==0xFF00u)?1u:0u;
        } else {
            if (start>=MB_HOLDING_REGISTERS) { if(!broadcast) exception_reply(mb,fn,2u); return; }
            mb->holding_registers[start]=value;
        }
        if(!broadcast) send_adu(mb,f,6u);
    } else if (fn==15u || fn==16u) {
        if(n<9u) { if(!broadcast) exception_reply(mb,fn,3u); return; }
        start=get16(&f[2]); qty=get16(&f[4]); uint8_t bytes=f[6];
        if(fn==15u) {
            if(!qty || qty>196u || (uint32_t)start+qty>MB_COILS || bytes!=(qty+7u)/8u || n!=(uint16_t)(9u+bytes)) { if(!broadcast) exception_reply(mb,fn,3u); return; }
            for(uint16_t i=0;i<qty;i++) mb->coils[start+i]=(f[7u+i/8u]>>(i%8u))&1u;
        } else {
            if(!qty || qty>123u || (uint32_t)start+qty>MB_HOLDING_REGISTERS || bytes!=qty*2u || n!=(uint16_t)(9u+bytes)) { if(!broadcast) exception_reply(mb,fn,3u); return; }
            for(uint16_t i=0;i<qty;i++) mb->holding_registers[start+i]=get16(&f[7u+2u*i]);
        }
        if(!broadcast) { memcpy(out,f,6u); send_adu(mb,out,6u); }
    } else if(!broadcast) exception_reply(mb,fn,1u);
}


static bool master_transaction(serial_port_t *serial, uint8_t *request, uint16_t request_len,
                               uint8_t *response, uint16_t *response_len, uint32_t timeout_ms)
{
    uint16_t crc=ModbusRTU_CRC16(request,request_len);
    request[request_len++]=(uint8_t)crc; request[request_len++]=(uint8_t)(crc>>8);
    if (!SerialPort_Write(serial,request,request_len)) return false;
    if (!SerialPort_ReadByte(serial,&response[0],timeout_ms)) return false;
    if (!SerialPort_ReadByte(serial,&response[1],timeout_ms)) return false;
    if ((response[1]&0x80u)!=0u) {
        if (!SerialPort_ReadByte(serial,&response[2],timeout_ms) ||
            !SerialPort_ReadByte(serial,&response[3],timeout_ms) ||
            !SerialPort_ReadByte(serial,&response[4],timeout_ms)) return false;
        *response_len=5u;
    } else if (request[1]==3u || request[1]==4u) {
        if (!SerialPort_ReadByte(serial,&response[2],timeout_ms)) return false;
        uint16_t remain=(uint16_t)response[2]+2u;
        if (remain>MB_ADU_MAX-3u) return false;
        for (uint16_t i=0;i<remain;i++)
            if (!SerialPort_ReadByte(serial,&response[3u+i],timeout_ms)) return false;
        *response_len=(uint16_t)(3u+remain);
    } else {
        for (uint16_t i=2u;i<8u;i++)
            if (!SerialPort_ReadByte(serial,&response[i],timeout_ms)) return false;
        *response_len=8u;
    }
    uint16_t got=(uint16_t)response[*response_len-2u]|
                 ((uint16_t)response[*response_len-1u]<<8);
    if (ModbusRTU_CRC16(response,(uint16_t)(*response_len-2u))!=got) return false;
    return response[0]==request[0] && response[1]==request[1];
}

bool ModbusRTU_MasterReadRegisters(serial_port_t *serial, uint8_t slave, uint8_t fn,
                                   uint16_t start, uint16_t qty, uint16_t *values,
                                   uint32_t timeout_ms)
{
    if (!serial || !values || (fn!=3u && fn!=4u) || qty==0u || qty>125u) return false;
    uint8_t request[8]={slave,fn,(uint8_t)(start>>8),(uint8_t)start,
                        (uint8_t)(qty>>8),(uint8_t)qty,0u,0u};
    uint8_t response[MB_ADU_MAX]; uint16_t response_len=0u;
    if (!master_transaction(serial,request,6u,response,&response_len,timeout_ms)) return false;
    if (response_len!=(uint16_t)(5u+2u*qty) || response[2]!=(uint8_t)(2u*qty)) return false;
    for (uint16_t i=0;i<qty;i++) values[i]=get16(&response[3u+2u*i]);
    return true;
}

bool ModbusRTU_MasterWriteSingle(serial_port_t *serial, uint8_t slave, uint8_t fn,
                                 uint16_t address, uint16_t value, uint32_t timeout_ms)
{
    if (!serial || (fn!=5u && fn!=6u)) return false;
    if (fn==5u && value!=0u && value!=1u && value!=0xFF00u) return false;
    if (fn==5u && value==1u) value=0xFF00u;
    uint8_t request[8]={slave,fn,(uint8_t)(address>>8),(uint8_t)address,
                        (uint8_t)(value>>8),(uint8_t)value,0u,0u};
    uint8_t response[MB_ADU_MAX]; uint16_t response_len=0u;
    if (!master_transaction(serial,request,6u,response,&response_len,timeout_ms)) return false;
    return response_len==8u && memcmp(request,response,6u)==0;
}
