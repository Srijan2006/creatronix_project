#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H
#include "sensor_adc.h"
#include <stdbool.h>
#include <stdint.h>
typedef struct {sensor_adc_t*adc;float voltage[16];uint16_t raw[16];uint32_t valid_mask;} sensor_manager_t;
void SensorManager_Init(sensor_manager_t*,sensor_adc_t*);
bool SensorManager_Sample(sensor_manager_t*);
float SensorManager_GetVoltage(const sensor_manager_t*,uint8_t);
#endif
