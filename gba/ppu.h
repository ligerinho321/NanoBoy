#pragma once

#include "utils.h"

enum{
    gba_ppu_bg0_layer,
    gba_ppu_bg1_layer,
    gba_ppu_bg2_layer,
    gba_ppu_bg3_layer,
    gba_ppu_obj_layer,
    gba_ppu_layer_count
};

extern const char* gba_ppu_layer_names[gba_ppu_layer_count];


typedef union _gba_ppu_lcd_control_t {
    struct{
        uint8_t bg_mode : 3;
        uint8_t reserved : 1;
        uint8_t frame_select : 1;
        uint8_t hblank_interval_free : 1;
        uint8_t obj_mapping_1d : 1;
        uint8_t forced_blank : 1;
        uint8_t bg0_enabled : 1;
        uint8_t bg1_enabled : 1;
        uint8_t bg2_enabled : 1;
        uint8_t bg3_enabled : 1;
        uint8_t obj_enabled : 1;
        uint8_t window0_enabled : 1;
        uint8_t window1_enabled : 1;
        uint8_t obj_window_enabled : 1;
    };
    uint8_t b[2];
    uint16_t v;
} gba_ppu_lcd_control_t;

typedef struct _gba_ppu_lcd_status_t {
    bool vblank_flag : 1;
    bool hblank_flag : 1;
    bool lyc_flag : 1;
    bool vblank_irq_enabled : 1;
    bool hblank_irq_enabled : 1;
    bool lyc_irq_enabled : 1;
    uint8_t lyc : 8;
} gba_ppu_lcd_status_t;

typedef struct _gba_ppu_bg_control_t {
    uint8_t priority : 2;
    uint8_t tile_base_block : 2;
    uint8_t unused : 2;
    bool mosaic_enabled : 1;
    bool color_depth : 1;
    uint8_t map_base_block : 5;
    bool wraparound : 1;
    uint8_t map_size : 2;
} gba_ppu_bg_control_t;

typedef struct _gba_ppu_bg_scroll_t {
    gba_halfword_t x;
    gba_halfword_t y;
} gba_ppu_bg_scroll_t;

typedef struct _gba_ppu_affine_t {
    gba_halfword_t dx;
    gba_halfword_t dmx;
    gba_halfword_t dy;
    gba_halfword_t dmy;
    gba_word_t x;
    gba_word_t y;
    int32_t latch_x;
    int32_t latch_y;
} gba_ppu_affine_t;

typedef struct _gba_ppu_win_rect_t {
    uint8_t min_x;
    uint8_t min_y;
    uint8_t max_x;
    uint8_t max_y;
} gba_ppu_win_rect_t;

typedef struct _gba_ppu_mosaic_size_t {
    uint8_t width : 4;
    uint8_t height : 4;
} gba_ppu_mosaic_size_t;

typedef union _gba_ppu_special_effect_t {
    struct{
        bool bg0_first_target : 1;
        bool bg1_first_target : 1;
        bool bg2_first_target : 1;
        bool bg3_first_target : 1;
        bool obj_first_target : 1;
        bool bd_first_target : 1;
        uint8_t mode : 2;
        bool bg0_second_target : 1;
        bool bg1_second_target : 1;
        bool bg2_second_target : 1;
        bool bg3_second_target : 1;
        bool obj_second_target : 1;
        bool bd_second_target : 1;
        uint8_t unused : 2;
    };
    uint8_t b[2];
    uint16_t v;
} gba_ppu_special_effect_t;

typedef struct _gba_ppu_ev_t {
    uint8_t a;
    uint8_t b;
    uint8_t y;
} gba_ppu_ev_t;

typedef struct _gba_ppu_obj_pixel_t {
    uint16_t color;
    uint8_t priority;
    bool opaque;
    bool semi_transparent;
    bool mosaic;
} gba_ppu_obj_pixel_t;

typedef struct _gba_ppu_merge_order_t {
    uint8_t layer;
    uint8_t priority;
} gba_ppu_merge_order_t;


typedef struct _gba_ppu_t {
    gba_t* gba;

    bool layer_enabled[gba_ppu_layer_count];

    gba_ppu_lcd_control_t lcd_control;
    
    bool green_swap;
    
    gba_ppu_lcd_status_t lcd_status;
    
    uint8_t scanline;
    
    gba_ppu_bg_control_t bg_control[4];
    
    gba_ppu_bg_scroll_t bg_scroll[4];
    
    gba_ppu_affine_t bg2_affine;
    gba_ppu_affine_t bg3_affine;

    gba_ppu_win_rect_t win_rect[2];

    uint8_t win0_mask;
    uint8_t win1_mask;
    uint8_t obj_win_mask;
    uint8_t out_win_mask;

    gba_ppu_mosaic_size_t bg_mosaic_size;
    gba_ppu_mosaic_size_t obj_mosaic_size;

    gba_ppu_special_effect_t special_effect;
    gba_ppu_ev_t ev;

    uint8_t cram[gba_cram_length];
    uint8_t vram[gba_vram_length];
    uint8_t oam[gba_oam_length];
    
    bool dma_capture_latch;
    uint8_t forced_blank_cycles;
    
    uint16_t bg_scanline[4][gba_screen_width];

    gba_ppu_obj_pixel_t obj_scanline[gba_screen_width];
    bool obj_window[gba_screen_width];

    gba_ppu_merge_order_t merge_order[8];
    uint8_t merge_order_count;

    uint16_t screen[gba_screen_length];

    uint64_t frame_count;

    gba_ppu_handler_t* handlers;
} gba_ppu_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_ppu_init(gba_ppu_t* ppu,gba_t* gb);


void gba_ppu_add_handler(gba_t* gba,gba_ppu_handler_t* handler);
void gba_ppu_remove_handler(gba_t* gba,gba_ppu_handler_t* handler);


void gba_ppu_hblank(gba_ppu_t* ppu);
void gba_ppu_end_scanline(gba_ppu_t* ppu);
void gba_ppu_scanline_match(gba_ppu_t* ppu);

void gba_ppu_write_register_raw(gba_ppu_t* ppu,uint8_t value,uint32_t address);
uint8_t gba_ppu_read_register_raw(gba_ppu_t* ppu,uint32_t address);


void gba_ppu_write_cram_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address);
gba_word_t gba_ppu_read_cram_byte(gba_ppu_t* ppu,uint32_t address);

void gba_ppu_write_cram_halfword(gba_ppu_t* ppu,gba_halfword_t value,uint32_t address);
gba_word_t gba_ppu_read_cram_halfword(gba_ppu_t* ppu,uint32_t address);

void gba_ppu_write_cram_word(gba_ppu_t* ppu,gba_word_t value,uint32_t address);
gba_word_t gba_ppu_read_cram_word(gba_ppu_t* ppu,uint32_t address);


void gba_ppu_write_vram_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address);
gba_word_t gba_ppu_read_vram_byte(gba_ppu_t* ppu,uint32_t address);

void gba_ppu_write_vram_halfword(gba_ppu_t* ppu,gba_halfword_t value,uint32_t address);
gba_word_t gba_ppu_read_vram_halfword(gba_ppu_t* ppu,uint32_t address);

void gba_ppu_write_vram_word(gba_ppu_t* ppu,gba_word_t value,uint32_t address);
gba_word_t gba_ppu_read_vram_word(gba_ppu_t* ppu,uint32_t address);


void gba_ppu_write_oam_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address);
void gba_ppu_write_oam_halfword(gba_ppu_t* ppu,gba_halfword_t value,uint32_t address);
void gba_ppu_write_oam_word(gba_ppu_t* ppu,gba_word_t value,uint32_t address);

gba_word_t gba_ppu_read_oam(gba_ppu_t* ppu,uint32_t address);


void gba_ppu_reset(gba_ppu_t* ppu);

#ifdef __cplusplus
}
#endif