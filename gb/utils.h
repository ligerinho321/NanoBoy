#pragma once

#include "../common/common.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <time.h>
#include <zstd.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define gb_speed_step 0.25f
#define gb_speed_min 1.0f
#define gb_speed_max 15.0f

#define gb_high_pass_factor 0.996013f

enum {
    gb_clock_rate = 4194304,

    gb_bus_length = 0x10000,
    gb_vram_length = 0x4000,
    gb_wram_length = 0x8000,
    gb_oam_length = 0xA0,
    gb_hram_length = 0x7F,

    gb_oam_objects = gb_oam_length / 4,
    gb_object_width = 8,
    gb_object_min_height = 8,
    gb_object_max_height = 16,
    
    gb_tile_size = 8,

    gb_tilemap_columns = 32,
    gb_tilemap_rows = 32,

    gb_vblank_scanline = 144,
    gb_scanlines = 154,
    gb_scanline_cycles = 456,
    gb_frame_cycles = 70224,

    gb_screen_columns = 20,
    gb_screen_rows = 18,

    gb_screen_width = gb_screen_columns * gb_tile_size,
    gb_screen_height = gb_screen_rows * gb_tile_size,
    gb_screen_pixels = gb_screen_width * gb_screen_height,
    gb_screen_bytes_per_pixel = 3,
    gb_screen_pitch = gb_screen_width * gb_screen_bytes_per_pixel,
    gb_screen_length = gb_screen_pitch * gb_screen_height,

    gb_audio_sample_rate = 44100,
    gb_audio_channels = 2,
    gb_audio_bytes_per_sample = sizeof(int16_t),
    gb_audio_bits_per_sample = gb_audio_bytes_per_sample * 8,
    gb_audio_byte_rate = gb_audio_sample_rate * gb_audio_channels * gb_audio_bytes_per_sample,
    gb_audio_frame_samples = gb_frame_cycles / (gb_clock_rate / gb_audio_sample_rate),

    gb_audio_channel_volume_shift = 6,
    gb_audio_channel_min_output = -(8 << gb_audio_channel_volume_shift),
    gb_audio_channel_max_output = +(7 << gb_audio_channel_volume_shift),

    gb_audio_mixer_buffer_samples = gb_audio_frame_samples * gb_audio_channels,

    gb_ring_buffer_frames = 2,
    gb_ring_buffer_size = gb_audio_mixer_buffer_samples * gb_audio_bytes_per_sample * gb_ring_buffer_frames
};


typedef struct _gb_t gb_t;
typedef struct _gb_snapshot_t gb_snapshot_t;

typedef struct gb_rgb_t {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} gb_rgb_t;


typedef struct _gb_apu_handler_t {
    void (*callback)(void*);
    void* userdata;
    struct _gb_apu_handler_t* next;
} gb_apu_handler_t;

typedef struct _gb_ppu_handler_t {
    void (*callback)(void*);
    void* userdata;
    uint8_t scanline;
    uint16_t cycle;
    struct _gb_ppu_handler_t* next;
} gb_ppu_handler_t;

typedef struct _gb_cheat_code_t {
    uint8_t new_value;
    int16_t old_value;
    uint16_t address;
    bool* enabled;
    struct _gb_cheat_code_t* next;
} gb_cheat_code_t;


typedef struct _gb_memory_descriptor_t {
    void (*write)(void*,uint8_t,uint16_t);
    uint8_t (*read)(void*,uint16_t);
    void* data;
} gb_memory_descriptor_t;
