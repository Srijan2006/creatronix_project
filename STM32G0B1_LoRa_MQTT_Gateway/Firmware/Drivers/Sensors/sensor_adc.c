#include "sensor_adc.h"
bool SensorADC_Init(sensor_adc_t*s,ADC_HandleTypeDef*h,uint32_t n,float v,uint16_t fs){if(!s||!h||!n||n>16||v<=0||!fs)return false;s->hadc=h;s->channel_count=n;s->vref=v;s->full_scale=fs;for(int i=0;i<16;i++)s->raw[i]=0;return true;}
bool SensorADC_ReadChannel(sensor_adc_t*s,uint32_t ch,uint16_t*r,float*v){if(!s||ch>=s->channel_count||!r)return false;if(HAL_ADC_Start(s->hadc)!=HAL_OK)return false;if(HAL_ADC_PollForConversion(s->hadc,20)!=HAL_OK){HAL_ADC_Stop(s->hadc);return false;}*r=(uint16_t)HAL_ADC_GetValue(s->hadc);HAL_ADC_Stop(s->hadc);s->raw[ch]=*r;if(v)*v=(float)(*r)*s->vref/s->full_scale;return true;}
/* Multi-channel sequencing must be configured in CubeMX or added for the selected board. */
bool SensorADC_ReadAll(sensor_adc_t*s){if(!s)return false;for(uint32_t i=0;i<s->channel_count;i++){uint16_t v;if(!SensorADC_ReadChannel(s,i,&v,0))return false;}return true;}
