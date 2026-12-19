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

#define gba_store16(src,dst,address) memcpy(dst + (address),&src,2)
#define gba_load16(dst,src,address) memcpy(&dst,src + (address),2)

#define gba_store32(src,dst,address) memcpy(dst + (address),&src,4)
#define gba_load32(dst,src,address) memcpy(&dst,src + (address),4)

#define gba_store64(src,dst,address) memcpy(dst + (address),&src,8)
#define gba_load64(dst,src,address) memcpy(&dst,src + (address),8)


#define gba_speed_step 0.25f
#define gba_speed_min 1.0f
#define gba_speed_max 15.0f

enum {
    gba_clock_rate = 0x1000000,

    gba_bus_length = 0x100000000,
    
    gba_boot_length = 0x4000,
    
    gba_iwram_length = 0x8000,

    gba_ewram_length = 0x40000,

    gba_cram_length = 0x400,

    gba_vram_length = 0x18000,

    gba_oam_length = 0x400,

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


typedef struct _gba_io_descriptor_t {
    void (*write_byte)(void* data,uint8_t value,uint16_t address);
    uint8_t (*read_byte)(void* data,uint16_t address);

    void (*write_halfword)(void* data,uint16_t value,uint16_t address);
    uint16_t (*read_halfword)(void* data,uint16_t address);

    void (*write_word)(void* data,uint32_t value,uint16_t address);
    uint32_t (*read_word)(void* data,uint16_t address);
    
    void* data;
} gba_io_descriptor_t;