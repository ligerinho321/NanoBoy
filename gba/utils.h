#pragma once

#include "../common/common.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <ctype.h>
#include <time.h>


#ifdef _WIN32
#include <windows.h>
#endif
    
#define gba_speed_step 0.25f
#define gba_speed_min 1.0f
#define gba_speed_max 15.0f

enum {
    gba_clock_rate = 0x1000000,

    gba_bus_length = 0x100000000,
    
    gba_boot_length = 0x4000,
    gba_boot_address_mask = 0x3FFF,
    
    gba_iwram_length = 0x8000,
    gba_iwram_address_mask = 0x7FFF,

    gba_ewram_length = 0x40000,
    gba_ewram_address_mask = 0x3FFFF,

    gba_cram_length = 0x400,
    gba_cram_address_mask = 0x3FF,

    gba_vram_length = 0x18000,
    gba_vram_address_mask = 0x1FFFF,

    gba_oam_length = 0x400,
    gba_oam_address_mask = 0x3FF,

    gba_screen_width = 240,
    gba_screen_height = 160,
    gba_screen_length = gba_screen_width * gba_screen_height,

    gba_scanline_hblank_start_cycle = 1007,

    gba_scanline_cycles = 1232,
    gba_scanlines = 228,

    gba_vblank_start_scanline = 160,
    
    gba_frame_cycles = gba_scanlines * gba_scanline_cycles
};

typedef struct _gba_t gba_t;

typedef union _gba_halfword_t {
    uint8_t b[2];
    uint16_t v;
} gba_halfword_t;

typedef union _gba_register32_t {
    uint8_t b[4];
    uint32_t v;
} gba_word_t;

typedef struct _gba_ppu_handler_t {
    void (*callback)(void*);
    void* userdata;
    uint8_t scanline;
    uint16_t cycle;
    struct _gba_ppu_handler_t* next;
} gba_ppu_handler_t;

typedef struct _gba_apu_handler_t {
    void (*callback)(void*);
    void* userdata;
    struct _gba_apu_handler_t* next;
} gba_apu_handler_t;