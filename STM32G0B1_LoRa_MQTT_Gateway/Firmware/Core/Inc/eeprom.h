#ifndef EEPROM_H
#define EEPROM_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef bool (*eeprom_read_fn)(uint32_t,uint8_t*,size_t);
typedef bool (*eeprom_write_fn)(uint32_t,const uint8_t*,size_t);
typedef bool (*eeprom_erase_fn)(uint32_t,size_t);
typedef struct {uint32_t base_address;size_t capacity;eeprom_read_fn read;eeprom_write_fn write;eeprom_erase_fn erase;} eeprom_t;
bool EEPROM_Init(eeprom_t*,uint32_t,size_t,eeprom_read_fn,eeprom_write_fn,eeprom_erase_fn);
bool EEPROM_Read(eeprom_t*,uint32_t,void*,size_t);
bool EEPROM_Write(eeprom_t*,uint32_t,const void*,size_t);
bool EEPROM_Erase(eeprom_t*,uint32_t,size_t);
#endif
