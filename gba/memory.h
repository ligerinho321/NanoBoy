#pragma once

#include "utils.h"

typedef enum _gba_memory_access_t {    
    gba_nonsequential_access = 0x00,
    gba_sequential_access    = 0x01,
    gba_code_access          = 0x04,
    gba_dma_access           = 0x08,
} gba_memory_access_t;

typedef struct _gba_waitstate_control_t {
    uint8_t ws_sram;
    
    uint8_t ws0_first_access;
    uint8_t ws0_second_access;
    
    uint8_t ws1_first_access;
    uint8_t ws1_second_access;

    uint8_t ws2_first_access;
    uint8_t ws2_second_access;

    uint8_t phi;

    bool prefetch_enabled;
} gba_waitstate_control_t;

typedef struct _gba_memory_control_t {
    bool wram_disabled : 1;
    uint8_t unknown0 : 2;
    bool cgb_bootrom_disabled : 1;
    bool ewram_enabled : 1;
    uint8_t wram_waitstate : 4;
    uint8_t unknown1 : 4;
} gba_memory_control_t;

typedef struct _gba_memory_t {
    gba_t* gba;

    uint8_t ewram[gba_ewram_length];
    uint8_t iwram[gba_iwram_length];

    bool post_boot;
    
    gba_waitstate_control_t waitstate_control;
    uint8_t waitstate_table[8][2];
    
    gba_memory_control_t control;

    bool bus_locked;
    gba_word_t iwram_bus;
    gba_word_t bus;
} gba_memory_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_memory_init(gba_memory_t* memory,gba_t* gba);

void gba_memory_write_byte(gba_memory_t* memory,uint8_t value,uint32_t address,uint8_t access);
uint8_t gba_memory_read_byte(gba_memory_t* memory,uint32_t address,uint8_t access);

void gba_memory_write_halfword(gba_memory_t* memory,uint16_t value,uint32_t address,uint8_t access);
uint16_t gba_memory_read_halfword(gba_memory_t* memory,uint32_t address,uint8_t access);

void gba_memory_write_word(gba_memory_t* memory,uint32_t value,uint32_t address,uint8_t access);
uint32_t gba_memory_read_word(gba_memory_t* memory,uint32_t address,uint8_t access);



void gba_memory_poke_byte(gba_memory_t* memory,uint8_t value,uint32_t address);
uint8_t gba_memory_peek_byte(gba_memory_t* memory,uint32_t address);

uint16_t gba_memory_peek_halfword(gba_memory_t* memory,uint32_t address);

uint32_t gba_memory_peek_word(gba_memory_t* memory,uint32_t address);


void gba_memory_access(gba_memory_t* memory,int cycles);
void gba_memory_rom_access(gba_memory_t* memory,uint32_t address,uint8_t access,bool word);
void gba_memory_sram_access(gba_memory_t* memory,uint32_t address,uint8_t access);

void gba_memory_update_waitstate_table(gba_memory_t* memory);


void gba_memory_write_register_byte(gba_memory_t* memory,uint8_t value,uint32_t address);
gba_word_t gba_memory_read_register_byte(gba_memory_t* memory,uint32_t address);

void gba_memory_write_register_halfword(gba_memory_t* memory,gba_halfword_t value,uint32_t address);
gba_word_t gba_memory_read_register_halfword(gba_memory_t* memory,uint32_t address);

void gba_memory_write_register_word(gba_memory_t* memory,gba_word_t value,uint32_t address);
gba_word_t gba_memory_read_register_word(gba_memory_t* memory,uint32_t address);


void gba_memory_write_ewram_byte(gba_memory_t* memory,uint8_t value,uint32_t address);
gba_word_t gba_memory_read_ewram_byte(gba_memory_t* memory,uint32_t address);

void gba_memory_write_ewram_halfword(gba_memory_t* memory,gba_halfword_t value,uint32_t address);
gba_word_t gba_memory_read_ewram_halfword(gba_memory_t* memory,uint32_t address);

void gba_memory_write_ewram_word(gba_memory_t* memory,gba_word_t value,uint32_t address);
gba_word_t gba_memory_read_ewram_word(gba_memory_t* memory,uint32_t address);


void gba_memory_write_iwram_byte(gba_memory_t* memory,uint8_t value,uint32_t address);
gba_word_t gba_memory_read_iwram_byte(gba_memory_t* memory,uint32_t address);

void gba_memory_write_iwram_halfword(gba_memory_t* memory,gba_halfword_t value,uint32_t address);
gba_word_t gba_memory_read_iwram_halfword(gba_memory_t* memory,uint32_t address);

void gba_memory_write_iwram_word(gba_memory_t* memory,gba_word_t value,uint32_t address);
gba_word_t gba_memory_read_iwram_word(gba_memory_t* memory,uint32_t address);


void gba_memory_reset(gba_memory_t* memory);

#ifdef __cplusplus
}
#endif