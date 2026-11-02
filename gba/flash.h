#pragma once

#include "utils.h"

typedef struct _gba_flash_t {
    uint8_t* data;
    uint32_t length;
    
    bool id_mode;
    uint16_t id;

    uint8_t select_bank;
    uint8_t* bank_ptr;

    uint8_t mode_state;
    uint8_t command_state;
} gba_flash_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_flash_init(gba_flash_t* flash,uint32_t length,uint16_t id);

void gba_flash_uninit(gba_flash_t* flash);

void gba_flash_write(gba_flash_t* flash,uint8_t value,uint32_t address);

uint8_t gba_flash_read(gba_flash_t* flash,uint32_t address);

void gba_flash_reset(gba_flash_t* flash);

#ifdef __cplusplus
}
#endif
