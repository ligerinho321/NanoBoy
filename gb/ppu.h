#pragma once

#include "utils.h"

enum{
    gb_ppu_bg_layer,
    gb_ppu_obj_layer,
    gb_ppu_layer_count
};

extern const char* gb_ppu_layer_names[gb_ppu_layer_count];


typedef enum _gb_oam_glitch_type_t {
    gb_oam_none_glitch_type,
    gb_oam_write_glitch_type,
    gb_oam_read_id_glitch_type,
    gb_oam_read_glitch_type
} gb_oam_glitch_type_t;

typedef enum _gb_ppu_mode_t {
    gb_ppu_hblank_mode = 0x00,
    gb_ppu_vblank_mode = 0x01,
    gb_ppu_oam_mode = 0x02,
    gb_ppu_drawing_mode = 0x03,
    gb_ppu_mode_count
} gb_ppu_mode_t;

extern const char* gb_ppu_mode_names[gb_ppu_mode_count];


typedef enum _gb_tilemap_attribute_mask_t {
    gb_tilemap_palette_mask = 0x07,
    gb_tilemap_tile_bank_mask = 0x08,
    gb_tilemap_horizontal_flip_mask = 0x20,
    gb_tilemap_vertical_flip_mask = 0x40,
    gb_tilemap_priority_mask = 0x80
} gb_tilemap_attribute_mask_t;

typedef enum _gb_object_attribute_mask_t {
    gb_object_cgb_palette_mask = 0x07,
    gb_object_tile_bank_mask = 0x08,
    gb_object_dmg_palette_mask = 0x10,
    gb_object_horizontal_flip_mask = 0x20,
    gb_object_vertical_flip_mask = 0x40,
    gb_object_priority_mask = 0x80
} gb_object_attribute_mask_t;


typedef struct _gb_ppu_lcdc_t {
    bool tile_enabled : 1;
    bool object_enabled : 1;
    bool object_size : 1;
    bool bg_tilemap_area : 1;
    bool tiledata_area : 1;
    bool window_enabled : 1;
    bool window_tilemap_area : 1;
    bool lcd_enabled : 1;
} gb_ppu_lcdc_t;

typedef struct _gb_ppu_status_t {
    uint8_t mode : 2;
    bool lcy_equals_ly : 1;
    bool hblank_enabled : 1;
    bool vblank_enabled : 1;
    bool oam_enabled : 1;
    bool lyc_enabled : 1;
} gb_ppu_status_t;

typedef struct _gb_tile_fetcher_t {
    uint8_t step;
    uint16_t tile_address;
    uint8_t attribute;
    uint8_t lo;
    uint8_t hi;
} gb_tile_fetcher_t;

typedef struct _gb_object_fetcher_t {
    uint8_t step;
    uint16_t tile_address;
    uint8_t lo;
    uint8_t hi;
} gb_object_fetcher_t;

typedef struct _gb_object_t {
    uint8_t y;
    uint8_t x;
    uint8_t tile_index;
    uint8_t attribute;
} gb_object_t;

typedef struct _gb_pixel_fifo_entry_t {
    uint8_t palette_index;
    uint8_t color_index;
    bool priority;
    uint8_t index;
} gb_pixel_fifo_entry_t;

typedef struct _gb_pixel_fifo_t {
    gb_pixel_fifo_entry_t data[0x08];
    uint8_t front;
    uint8_t length;
} gb_pixel_fifo_t;

typedef struct _gb_ppu_state_t {
    gb_ppu_lcdc_t lcdc;
    gb_ppu_status_t status;
    
    uint8_t scy;
    uint8_t scx;
    
    uint8_t ly;
    uint8_t scanline;
    uint16_t cycle;

    uint8_t lyc;
    uint16_t _lyc;

    uint8_t wy;
    uint8_t wx;
    bool wy_enabled;
    bool wx_enabled;
    uint8_t window_ly;

    gb_tile_fetcher_t tile_fetcher;
    gb_object_fetcher_t object_fetcher;
    
    uint8_t object_found_index;
    bool fetch_window;
    uint8_t fetch_column;
    int drawn_pixels;
    bool fictitious_fetch;

    gb_object_t object_buffer[0x0A];
    uint8_t object_buffer_length;

    gb_pixel_fifo_t tile_fifo;
    gb_pixel_fifo_t object_fifo;

    bool status_irq_line;

    uint32_t off_cycle;

    uint64_t frame_count;
    bool first_frame;

    bool screen_index;
    uint8_t screen[2][gb_screen_length];

    gb_rgb_t event_screen_color;

    uint8_t vram[gb_vram_length];
    bool vram_bank;
    bool vram_write_blocked;
    bool vram_read_blocked;

    uint8_t oam[gb_oam_length];
    uint8_t oam_address;
    bool oam_write_blocked;
    bool oam_read_blocked;
} gb_ppu_state_t;

typedef struct _gb_ppu_t {
    gb_t* gb;

    gb_ppu_state_t state;

    bool interframe_blending;
    bool layer_enabled[gb_ppu_layer_count];

    uint8_t* current_screen;
    uint8_t* vram_bank_ptr;

    gb_memory_descriptor_t vram_descriptor;
    gb_memory_descriptor_t register_descriptor;
    gb_memory_descriptor_t oam_descriptor;
    gb_memory_descriptor_t vbk_register_descriptor;

    gb_ppu_handler_t* handlers;
} gb_ppu_t;


#ifdef __cplusplus
extern "C" {
#endif

void gb_pixel_fifo_pop(gb_pixel_fifo_t* fifo);


void gb_ppu_init(gb_ppu_t* ppu,gb_t* gb);

void gb_ppu_clock(gb_ppu_t* ppu,int cycles);

const uint8_t* gb_ppu_get_screen_buffer(gb_t* gb);

void gb_ppu_add_handler(gb_t* gb,gb_ppu_handler_t* handler);
void gb_ppu_remove_handler(gb_t* gb,gb_ppu_handler_t* handler);

void gb_ppu_write_vram(void* data,uint8_t value,uint16_t address);
uint8_t gb_ppu_read_vram(void* data,uint16_t address);
size_t gb_ppu_vram_absolute_address(gb_ppu_t* ppu,uint16_t relative_address);

void gb_ppu_write_register(void* data,uint8_t value,uint16_t address);

uint8_t gb_ppu_peek_register(gb_t* gb,uint16_t address);
uint8_t gb_ppu_read_register(void* data,uint16_t address);

void gb_ppu_write_vbk_register(void* data,uint8_t value,uint16_t address);

uint8_t gb_ppu_peek_vbk_register(gb_t* gb);
uint8_t gb_ppu_read_vbk_register(void* data,uint16_t address);

void gb_ppu_write_oam(void* data,uint8_t value,uint16_t address);
uint8_t gb_ppu_read_oam(void* data,uint16_t address);
void gb_ppu_oam_glitch(gb_ppu_t* ppu,uint16_t address,uint8_t type);
size_t gb_ppu_oam_absolute_address(gb_ppu_t* ppu,uint16_t relative_address);

void gb_ppu_map(gb_ppu_t* ppu);

void gb_ppu_init_vram_after_skip_boot_dmg(gb_ppu_t* ppu);

void gb_ppu_reset(gb_ppu_t* ppu);
void gb_ppu_skip_boot(gb_ppu_t* ppu);

void gb_ppu_save_state(gb_ppu_t* ppu,gb_snapshot_t* snapshot);
void gb_ppu_load_state(gb_ppu_t* ppu,gb_snapshot_t* snapshot);

#ifdef __cplusplus
}
#endif