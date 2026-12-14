#ifndef SENSOR_ADC_H
#define SENSOR_ADC_H
#include "stm32g0xx_hal.h"
#include <stdbool.h>
#include <stdint.h>
typedef struct {ADC_HandleTypeDef*hadc;uint32_t channel_count;uint16_t raw[16];float vref;uint16_t full_scale;} sensor_adc_t;
bool SensorADC_Init(sensor_adc_t*,ADC_HandleTypeDef*,uint32_t,float,uint16_t);
bool SensorADC_ReadChannel(sensor_adc_t*,uint32_t,uint16_t*,float*);
bool SensorADC_ReadAll(sensor_adc_t*);
#endif
