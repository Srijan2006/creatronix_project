#include "sensor_manager.h"
void SensorManager_Init(sensor_manager_t*m,sensor_adc_t*a){if(m){m->adc=a;m->valid_mask=0;for(int i=0;i<16;i++){m->raw[i]=0;m->voltage[i]=0;}}}
bool SensorManager_Sample(sensor_manager_t*m){if(!m||!m->adc)return false;m->valid_mask=0;for(uint8_t i=0;i<m->adc->channel_count;i++){float v;uint16_t r;if(SensorADC_ReadChannel(m->adc,i,&r,&v)){m->raw[i]=r;m->voltage[i]=v;m->valid_mask|=1UL<<i;}}return m->valid_mask!=0;}
float SensorManager_GetVoltage(const sensor_manager_t*m,uint8_t c){return m&&c<16&&(m->valid_mask&(1UL<<c))?m->voltage[c]:0.0f;}
