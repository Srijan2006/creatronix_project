#include "mqtt_client.h"
#include <string.h>

static size_t putstr(uint8_t *b,size_t p,const char *s)
{
    size_t n=strlen(s); b[p++]=(uint8_t)(n>>8); b[p++]=(uint8_t)n;
    memcpy(&b[p],s,n); return p+n;
}
static size_t rem_len(uint8_t *b,size_t n)
{
    size_t p=1;
    do { uint8_t d=(uint8_t)(n%128); n/=128; if(n) d|=0x80; b[p++]=d; } while(n);
    return p;
}
static bool send_packet(mqtt_client_t *c,uint8_t hdr,uint8_t *body,size_t n)
{
    uint8_t b[512]; if(n>500) return false;
    b[0]=hdr; size_t p=rem_len(b,n); memcpy(&b[p],body,n); p+=n;
    return c->write && c->write(b,p,5000)==0;
}
void MQTT_Init(mqtt_client_t *c,mqtt_write_fn w,mqtt_read_fn r)
{ memset(c,0,sizeof(*c)); c->write=w; c->read=r; c->packet_id=1; }

bool MQTT_Connect(mqtt_client_t *c,const char *id,const char *user,const char *pass,uint16_t ka)
{
    uint8_t b[512]; size_t p=0;
    p=putstr(b,p,"MQTT"); b[p++]=4;
    uint8_t flags=2;
    if(user && user[0]) flags|=0x80;
    if(pass && pass[0]) flags|=0x40;
    b[p++]=flags; b[p++]=(uint8_t)(ka>>8); b[p++]=(uint8_t)ka;
    p=putstr(b,p,id);
    if(user && user[0]) p=putstr(b,p,user);
    if(pass && pass[0]) p=putstr(b,p,pass);
    if(!send_packet(c,0x10,b,p)) return false;
    uint8_t r[8]; int n=c->read(r,sizeof(r),5000);
    return n>=4 && r[0]==0x20 && r[3]==0;
}
bool MQTT_Publish(mqtt_client_t *c,const char *topic,const char *payload,uint8_t qos)
{
    if(qos>1) return false;
    uint8_t b[512]; size_t p=putstr(b,0,topic);
    if(qos) { uint16_t id=++c->packet_id; b[p++]=(uint8_t)(id>>8); b[p++]=(uint8_t)id; }
    size_t n=strlen(payload); if(p+n>500) return false;
    memcpy(&b[p],payload,n); p+=n;
    if(!send_packet(c,(uint8_t)(0x30|(qos<<1)),b,p)) return false;
    if(qos==1) { uint8_t r[8]; int k=c->read(r,sizeof(r),5000); return k>=4 && r[0]==0x40; }
    return true;
}
bool MQTT_Subscribe(mqtt_client_t *c,const char *topic,uint8_t qos)
{
    if(qos>1) return false;
    uint8_t b[256]; uint16_t id=++c->packet_id;
    b[0]=(uint8_t)(id>>8); b[1]=(uint8_t)id;
    size_t p=putstr(b,2,topic); b[p++]=qos;
    if(!send_packet(c,0x82,b,p)) return false;
    uint8_t r[16]; int n=c->read(r,sizeof(r),5000);
    return n>=5 && r[0]==0x90;
}
bool MQTT_Poll(mqtt_client_t *c,uint32_t timeout)
{
    uint8_t h[2]; int n=c->read(h,sizeof(h),timeout);
    if(n<2 || (h[0]>>4)!=3) return false;
    size_t rem=h[1]&0x7F; if(rem>sizeof(c->rx)) return false;
    size_t got=0;
    while(got<rem) { int k=c->read(c->rx+got,rem-got,timeout); if(k<=0) return false; got+=(size_t)k; }
    if(rem<2) return false;
    uint16_t tl=(uint16_t)((c->rx[0]<<8)|c->rx[1]);
    if((size_t)tl+2>rem) return false;
    /* Application can parse topic and payload from c->rx after this call. */
    return true;
}
bool MQTT_Disconnect(mqtt_client_t *c)
{
    const uint8_t packet[2] = {0xE0, 0x00};
    return c->write && c->write(packet, sizeof(packet), 1000) == 0;
}
