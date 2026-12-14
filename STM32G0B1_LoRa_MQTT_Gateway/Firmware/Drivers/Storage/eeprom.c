#include "eeprom.h"
bool EEPROM_Init(eeprom_t*e,uint32_t b,size_t n,eeprom_read_fn r,eeprom_write_fn w,eeprom_erase_fn x){if(!e||!n||!r||!w||!x)return false;e->base_address=b;e->capacity=n;e->read=r;e->write=w;e->erase=x;return true;}
static bool valid(eeprom_t*e,uint32_t o,size_t n){return e&&o<=e->capacity&&n<=e->capacity-o;}
bool EEPROM_Read(eeprom_t*e,uint32_t o,void*d,size_t n){return d&&valid(e,o,n)&&e->read(e->base_address+o,d,n);}
bool EEPROM_Write(eeprom_t*e,uint32_t o,const void*d,size_t n){return d&&valid(e,o,n)&&e->write(e->base_address+o,d,n);}
bool EEPROM_Erase(eeprom_t*e,uint32_t o,size_t n){return valid(e,o,n)&&e->erase(e->base_address+o,n);}
