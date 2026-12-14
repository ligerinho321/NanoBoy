#pragma once

#include "utils.h"
#include "eeprom.h"
#include "flash.h"

enum {
    gba_cartridge_rom_min_length    = 0x000000C0,
    gba_cartridge_rom_max_length    = 0x02000000,
    gba_cartridge_rom_address_mask  = 0x01FFFFFF,
};

typedef enum _gba_cartridge_backup_t {
    gba_cartridge_none_backup,
    gba_cartridge_eeprom_backup,
    gba_cartridge_sram_backup,
    gba_cartridge_flash512_backup,
    gba_cartridge_flash1m_backup,
    gba_cartridge_flash_backup,
} gba_cartridge_backup_t;

typedef struct _gba_cartridge_io_t {
    uint8_t data : 4;
    uint8_t direction : 4;
    bool read_enabled : 1;
} gba_cartridge_io_t;

typedef struct _gba_cartridge_t {
    gba_t* gba;

    uint8_t* rom;
    size_t rom_length;

    uint8_t* sram;
    size_t sram_length;
    uint32_t sram_address_mask;

    gba_flash_t flash;

    gba_eeprom_t eeprom;
    
    uint32_t eeprom_address;
    uint32_t eeprom_mask;

    uint8_t backup_type;

    gba_cartridge_io_t io;
} gba_cartridge_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_cartridge_init(gba_cartridge_t* cartridge,gba_t* gba);

bool gba_cartridge_load(gba_cartridge_t* cartridge,uint8_t* rom,size_t length);
void gba_cartridge_unload(gba_cartridge_t* cartridge);

void gba_cartridge_save_ram(gba_t* gba,const char* path);
void gba_cartridge_load_ram(gba_t* gba,const char* path);

uint8_t gba_cartridge_get_backup_type(uint8_t* rom,size_t length);

bool gba_cartridge_rom_is_valid(const uint8_t* rom,size_t length);
bool gba_cartridge_verify_header_nintendo_logo(const uint8_t* rom);
bool gba_cartridge_verify_header_checksum(const uint8_t* rom);


void gba_cartridge_write_rom0_byte(gba_cartridge_t* cartridge,uint8_t value,uint32_t address);
uint32_t gba_cartridge_read_rom0_byte(gba_cartridge_t* cartridge,uint32_t address);

void gba_cartridge_write_rom0_halfword(gba_cartridge_t* cartridge,uint16_t value,uint32_t address);
uint32_t gba_cartridge_read_rom0_halfword(gba_cartridge_t* cartridge,uint32_t address);

void gba_cartridge_write_rom0_word(gba_cartridge_t* cartridge,uint32_t value,uint32_t address);
uint32_t gba_cartridge_read_rom0_word(gba_cartridge_t* cartridge,uint32_t address);


uint32_t gba_cartridge_read_rom1_byte(gba_cartridge_t* cartridge,uint32_t address);

uint32_t gba_cartridge_read_rom1_halfword(gba_cartridge_t* cartridge,uint32_t address);

uint32_t gba_cartridge_read_rom1_word(gba_cartridge_t* cartridge,uint32_t address);


void gba_cartridge_write_rom2_byte(gba_cartridge_t* cartridge,uint8_t value,uint32_t address);
uint32_t gba_cartridge_read_rom2_byte(gba_cartridge_t* cartridge,uint32_t address);

void gba_cartridge_write_rom2_halfword(gba_cartridge_t* cartridge,uint16_t value,uint32_t address);
uint32_t gba_cartridge_read_rom2_halfword(gba_cartridge_t* cartridge,uint32_t address);

void gba_cartridge_write_rom2_word(gba_cartridge_t* cartridge,uint32_t value,uint32_t address);
uint32_t gba_cartridge_read_rom2_word(gba_cartridge_t* cartridge,uint32_t address);


void gba_cartridge_write_sram(gba_cartridge_t* cartridge,uint8_t value,uint32_t address);
uint32_t gba_cartridge_read_sram(gba_cartridge_t* cartridge,uint32_t address);


void gba_cartridge_reset(gba_cartridge_t* cartridge);

#ifdef __cplusplus
}
#endif