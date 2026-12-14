#pragma once

#include "utils.h"

typedef struct _gba_eeprom_t {
    uint8_t* data;
    uint32_t length;
    uint8_t address_length;
    uint16_t address_mask;

    uint8_t state;
    uint16_t address;
    uint8_t bit_count;
    uint64_t write_data;
} gba_eeprom_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_eeprom_init(gba_eeprom_t* eeprom,const char* path);
void gba_eeprom_uninit(gba_eeprom_t* eeprom);

void gba_eeprom_write(gba_eeprom_t* eeprom,bool bit);
bool gba_eeprom_read(gba_eeprom_t* eeprom);

void gba_eeprom_reset(gba_eeprom_t* eeprom);

#ifdef __cplusplus
}
#endif