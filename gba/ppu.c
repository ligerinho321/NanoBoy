#include "ppu.h"
#include "gba.h"

enum {
    gba_ppu_special_effect_none,
    gba_ppu_special_effect_alpha_blending,
    gba_ppu_special_effect_brightness,
    gba_ppu_special_effect_darkeness
};

enum{
    gba_ppu_object_normal_mode,
    gba_ppu_object_semi_transparent_mode,
    gba_ppu_object_window_mode,
    gba_ppu_object_prohibited_mode
};

enum{
    gba_ppu_object_square_shape,
    gba_ppu_object_horizontal_shape,
    gba_ppu_object_vertical_shape,
    gba_ppu_object_prohibited_shape
};

typedef struct _gba_ppu_obj_size_t {
    uint8_t width;
    uint8_t height;
} gba_ppu_obj_size_t;

typedef union _gba_ppu_obj_at0_t {
    struct{
        uint8_t y : 8;
        uint8_t affine_enabled : 1;
        uint8_t double_size : 1;
        uint8_t mode : 2;
        uint8_t mosaic : 1;
        uint8_t color_depth : 1;
        uint8_t shape : 2;
    };
    uint16_t v;
} gba_ppu_obj_at0_t;

typedef union _gba_ppu_obj_at1_t {
    struct{
        uint16_t x : 9;
        uint16_t affine_group : 5;
        uint16_t size : 2;
    };
    uint16_t v;
} gba_ppu_obj_at1_t;

typedef union _gba_ppu_obj_at2_t {
    struct{
        uint16_t tile_index : 10;
        uint16_t priority : 2;
        uint16_t palette_index : 4;
    };
    uint16_t v;
} gba_ppu_obj_at2_t;



void gba_ppu_init(gba_ppu_t* ppu,gba_t* gba){
    ppu->gba = gba;
}


void gba_ppu_add_handler(gba_t* gba,gba_ppu_handler_t* handler){
    gba_list_add_element(gba->ppu.handlers,handler,gba_ppu_handler_t);
}

void gba_ppu_remove_handler(gba_t* gba,gba_ppu_handler_t* handler){
    gba_list_remove_element(gba->ppu.handlers,handler,gba_ppu_handler_t);
}


static inline uint16_t gba_ppu_alpha_blending(gba_ppu_ev_t ev,uint16_t f,uint16_t s){

    uint8_t r = (((f >> 0x00) & 0x1F) * ev.a + ((s >> 0x00) & 0x1F) * ev.b) >> 0x04;
    uint8_t g = (((f >> 0x05) & 0x1F) * ev.a + ((s >> 0x05) & 0x1F) * ev.b) >> 0x04;
    uint8_t b = (((f >> 0x0A) & 0x1F) * ev.a + ((s >> 0x0A) & 0x1F) * ev.b) >> 0x04;
    
    if(r > 0x1F) r = 0x1F;
    if(g > 0x1F) g = 0x1F;
    if(b > 0x1F) b = 0x1F;

    return (r << 0x00) | (g << 0x05) | (b << 0x0A);
}

static inline uint16_t gba_ppu_brightness(gba_ppu_ev_t ev,uint16_t f){

    uint8_t r = (f >> 0x00) & 0x1F;
    uint8_t g = (f >> 0x05) & 0x1F;
    uint8_t b = (f >> 0x0A) & 0x1F;

    r += ((0x1F - r) * ev.y) >> 0x04;
    g += ((0x1F - g) * ev.y) >> 0x04;
    b += ((0x1F - b) * ev.y) >> 0x04;

    return (r << 0x00) | (g << 0x05) | (b << 0x0A);
}

static inline uint16_t gba_ppu_darkness(gba_ppu_ev_t ev,uint16_t a){

    uint8_t r = (a >> 0x00) & 0x1F;
    uint8_t g = (a >> 0x05) & 0x1F;
    uint8_t b = (a >> 0x0A) & 0x1F;

    r -= (r * ev.y) >> 0x04;
    g -= (g * ev.y) >> 0x04;
    b -= (b * ev.y) >> 0x04;

    return (r << 0x00) | (g << 0x05) | (b << 0x0A);
}


static inline void gba_ppu_bg_apply_mosaic_h(gba_ppu_t* ppu,uint8_t index){
    
    if(!ppu->bg_control[index].mosaic_enabled || !ppu->bg_mosaic_size.width) return;

    uint16_t* buffer = ppu->bg_scanline[index];

    uint8_t mosaic_width = ppu->bg_mosaic_size.width + 1;
    
    for(int i = 0; i < gba_screen_width; i += mosaic_width){
        
        uint16_t color = buffer[i];

        for(int j = 1; j < mosaic_width && i + j < gba_screen_width; ++j){
            buffer[i + j] = color;
        }
    }
}


static void gba_ppu_render_bg_text(gba_ppu_t* ppu,uint8_t index){

    uint16_t* dst = ppu->bg_scanline[index];
    gba_ppu_bg_control_t* control = ppu->bg_control + index;
    gba_ppu_bg_scroll_t* scroll = ppu->bg_scroll + index;

    uint32_t tile_base_address = control->tile_base_block << 14;
    uint32_t map_base_address = control->map_base_block << 11;
    
    bool wide = (control->map_size & 1) != 0;
    bool heigh = (control->map_size & 2) != 0;

    uint8_t map_columns = wide ? 64 : 32;

    uint16_t map_width = wide ? 512 : 256;
    uint16_t map_height = heigh ? 512 : 256;

    uint16_t sx = scroll->x.v & (map_width - 1); // 0-511
    uint8_t tx = sx >> 3; // 0-63
    uint8_t start_x = sx & 7; // 0-7

    uint16_t y = ppu->scanline;

    if(control->mosaic_enabled && ppu->bg_mosaic_size.height){
        y -= y % (ppu->bg_mosaic_size.height + 1);
    }

    uint16_t sy = (y + scroll->y.v) & (map_height - 1); // 0-511
    uint8_t ty = sy >> 3; // 0-63
    uint8_t start_y = sy & 7; // 0-7
    
    int x = 0;

    // 8bpp
    if(control->color_depth){

        uint16_t* palette = (uint16_t*)ppu->cram;

        while(x < gba_screen_width){
            
            uint8_t sb = (tx >> 5) + ((ty >> 5) << wide); // 0-3
            
            uint32_t entry_address = map_base_address + (sb << 11) + ((ty & 31) << 6) + ((tx & 31) << 1);

            uint16_t entry = *(uint16_t*)(ppu->vram + entry_address);

            uint16_t tile_index = entry & 0x3FF;
            bool horizontal_flip = (entry & 0x400) != 0;
            bool vertical_flip = (entry & 0x800) != 0;

            uint8_t y_offset = vertical_flip ? 7 - start_y : start_y;

            uint8_t* tile = ppu->vram + tile_base_address + (tile_index << 6) + (y_offset << 3);

            for(; start_x < 8 && x < gba_screen_width; ++start_x, ++x){

                uint8_t x_offset = horizontal_flip ? 7 - start_x : start_x;

                uint8_t color_index = tile[x_offset];

                *dst++ = color_index ? palette[color_index] : 0x8000;
            }

            tx = (tx + 1) & (map_columns - 1);
            start_x = 0;
        }
    }
    // 4bpp
    else{
        while(x < gba_screen_width){
            
            uint8_t sb = (tx >> 5) + ((ty >> 5) << wide); // 0-3
            
            uint32_t entry_address = map_base_address + (sb << 11) + ((ty & 31) << 6) + ((tx & 31) << 1);

            uint16_t entry = *(uint16_t*)(ppu->vram + entry_address);

            uint16_t tile_index = entry & 0x3FF;
            bool horizontal_flip = (entry & 0x400) != 0;
            bool vertical_flip = (entry & 0x800) != 0;

            uint8_t y_offset = vertical_flip ? 7 - start_y : start_y;

            uint8_t* tile = ppu->vram + tile_base_address + (tile_index << 5) + (y_offset << 2);

            uint8_t palette_index = (entry >> 12) & 15;

            uint16_t* palette = (uint16_t*)ppu->cram + (palette_index << 4);

            for(; start_x < 8 && x < gba_screen_width; ++start_x, ++x){

                uint8_t x_offset = horizontal_flip ? 7 - start_x : start_x;

                uint8_t color_index = tile[x_offset >> 1];
                color_index = (color_index >> ((x_offset & 1) ? 4 : 0)) & 15;

                *dst++ = color_index ? palette[color_index] : 0x8000;
            }

            tx = (tx + 1) & (map_columns - 1);
            start_x = 0;
        }
    }

    gba_ppu_bg_apply_mosaic_h(ppu,index);
}

static void gba_ppu_render_bg_affine(gba_ppu_t* ppu,bool bg2){

    uint8_t index = bg2 ? 2 : 3;

    uint16_t* dst = ppu->bg_scanline[index];
    gba_ppu_bg_control_t* control = ppu->bg_control + index;
    gba_ppu_affine_t* affine = bg2 ? &ppu->bg2_affine : &ppu->bg3_affine;

    uint32_t size = 128 << control->map_size;
    uint32_t columns = size >> 3;

    uint8_t* base_tile = ppu->vram + (control->tile_base_block << 14);
    uint8_t* base_map = ppu->vram + (control->map_base_block << 11);

    int32_t src_x = affine->latch_x;
    int32_t src_y = affine->latch_y;
    int16_t dx = affine->dx.v;
    int16_t dy = affine->dy.v;

    for(int x = 0; x < gba_screen_width; ++x, src_x += dx, src_y += dy){

        int32_t px = src_x >> 8;
        int32_t py = src_y >> 8;

        if(control->wraparound){
            px &= (size - 1);
            py &= (size - 1);
        }

        uint32_t result = 0x8000;

        if((uint32_t)px < size && (uint32_t)py < size){

            uint8_t col = px >> 3;
            uint8_t row = py >> 3;
            uint8_t x_start = px & 7;
            uint8_t y_start = py & 7;

            uint8_t tile_index = base_map[row * columns + col];
            uint8_t color_index = base_tile[(tile_index << 6) | (y_start << 3) | x_start];

            if(color_index > 0){
                result = *((uint16_t*)ppu->cram + color_index);
            }
        }

        *dst++ = result;
    }

    gba_ppu_bg_apply_mosaic_h(ppu,index);
}

static void gba_ppu_render_bg_bitmap3(gba_ppu_t* ppu){

    int32_t src_x = ppu->bg2_affine.latch_x;
    int32_t src_y = ppu->bg2_affine.latch_y;
    int16_t dx = ppu->bg2_affine.dx.v;
    int16_t dy = ppu->bg2_affine.dy.v;

    uint16_t* dst = ppu->bg_scanline[2];
    
    uint8_t* fb = ppu->vram;

    for(int x = 0; x < gba_screen_width; ++x, src_x += dx, src_y += dy){

        int32_t px = src_x >> 8;
        int32_t py = src_y >> 8;

        if((uint32_t)px < 240 && (uint32_t)py < 160){
            *dst++ = *((uint16_t*)fb + (py * 240 + px));
        }
        else{
            *dst++ = 0x8000;
        }
    }

    gba_ppu_bg_apply_mosaic_h(ppu,2);
}

static void gba_ppu_render_bg_bitmap4(gba_ppu_t* ppu){
    int32_t src_x = ppu->bg2_affine.latch_x;
    int32_t src_y = ppu->bg2_affine.latch_y;
    int16_t dx = ppu->bg2_affine.dx.v;
    int16_t dy = ppu->bg2_affine.dy.v;

    uint16_t* dst = ppu->bg_scanline[2];

    uint8_t* fb = ppu->vram + (ppu->lcd_control.frame_select ? 0xA000 : 0x0000);

    for(int x = 0; x < gba_screen_width; ++x, src_x += dx, src_y += dy){

        int32_t px = src_x >> 8;
        int32_t py = src_y >> 8;

        uint32_t result = 0x8000;

        if((uint32_t)px < 240 && (uint32_t)py < 160){
            
            uint8_t index = fb[py * 240 + px];

            if(index > 0){
                result = *((uint16_t*)ppu->cram + index);
            }
        }

        *dst++ = result;
    }

    gba_ppu_bg_apply_mosaic_h(ppu,2);
}

static void gba_ppu_render_bg_bitmap5(gba_ppu_t* ppu){
    int32_t src_x = ppu->bg2_affine.latch_x;
    int32_t src_y = ppu->bg2_affine.latch_y;
    int16_t dx = ppu->bg2_affine.dx.v;
    int16_t dy = ppu->bg2_affine.dy.v;

    uint16_t* dst = ppu->bg_scanline[2];

    uint8_t* fb = ppu->vram + (ppu->lcd_control.frame_select ? 0xA000 : 0x0000);

    for(int x = 0; x < gba_screen_width; ++x, src_x += dx, src_y += dy){

        int32_t px = src_x >> 8;
        int32_t py = src_y >> 8;

        if((uint32_t)px < 160 && (uint32_t)py < 128){
            *dst++ = *((uint16_t*)fb + (py * 160 + px));
        }
        else{
            *dst++ = 0x8000;
        }
    }

    gba_ppu_bg_apply_mosaic_h(ppu,2);
}



static inline void gba_ppu_obj_apply_mosaic_h(gba_ppu_t* ppu){

    if(!ppu->obj_mosaic_size.width) return;

    gba_ppu_obj_pixel_t* latch = NULL;
    gba_ppu_obj_pixel_t* current = ppu->obj_scanline;

    uint8_t counter = 0;
    uint8_t width = ppu->obj_mosaic_size.width + 1;

    for(int x = 0; x < gba_screen_width; ++x){

        if(!counter || !current->mosaic || !latch->mosaic || current->priority < latch->priority){
            latch = current;
        }
        else{
            *current = *latch;
        }

        if(++counter >= width) counter = 0;

       ++current;
    }
}

static inline void gba_ppu_obj_put_pixel(gba_ppu_t* ppu,int x,uint16_t* palette,uint8_t color_index,uint8_t mode,uint8_t priority,bool mosaic){

    if(mode == gba_ppu_object_window_mode && color_index > 0){
        ppu->obj_window[x] = 1;
    }
    else{
        gba_ppu_obj_pixel_t* pixel = ppu->obj_scanline + x;

        if(!pixel->opaque || pixel->priority > priority){

            if(color_index > 0){
                pixel->color = palette[color_index];
                pixel->opaque = true;
                pixel->semi_transparent = mode == gba_ppu_object_semi_transparent_mode;
            }

            pixel->priority = priority;
            pixel->mosaic = mosaic;
        }
    }
}


static void gba_ppu_render_sprites(gba_ppu_t* ppu){
    // TODO: Como funciona a renderização com a forma proibida ?
    static const gba_ppu_obj_size_t obj_size[4][4] = {
        {  {8,8},  {16,8},  {8,16}, {8,8}},
        {{16,16},  {32,8},  {8,32}, {8,8}},
        {{32,32}, {32,16}, {16,32}, {8,8}},
        {{64,64}, {64,32}, {32,64}, {8,8}}
    };

    memset(ppu->obj_scanline,0x00,sizeof(ppu->obj_scanline));

    gba_ppu_obj_at0_t at0 = {0};
    gba_ppu_obj_at1_t at1 = {0};
    gba_ppu_obj_at2_t at2 = {0};

    uint16_t* cram = (uint16_t*)(ppu->cram + 0x200);
    
    uint8_t* base_tile = ppu->vram + 0x10000;

    bool bitmap = ppu->lcd_control.bg_mode >= 3;
    
    bool one_d = ppu->lcd_control.obj_vram_mapping;

    uint8_t mh = ppu->obj_mosaic_size.height + 1;

    for(int i = 0; i < 128; ++i){
        uint16_t* oam = (uint16_t*)(ppu->oam + (i << 0x03));

        at0.v = oam[0];
        at1.v = oam[1];
        at2.v = oam[2];

        if(!at0.affine_enabled && at0.double_size) continue;

        // TODO: No modo proibido o sprite é descartado ?
        if(at0.mode == gba_ppu_object_prohibited_mode) continue;

        gba_ppu_obj_size_t size = obj_size[at1.size][at0.shape];

        uint8_t bw = size.width << at0.double_size;
        uint8_t bh = size.height << at0.double_size;

        int y_start = (ppu->scanline - at0.y) & 0xFF;
        
        if(y_start >= bh) continue;
        
        if(at0.mosaic && at0.mode != gba_ppu_object_window_mode && ppu->obj_mosaic_size.width){
            y_start -= ppu->scanline % mh;
            if(y_start < 0){
                y_start = 0;
            }
        }

        // sign extend
        int x = (at1.x >= 256) ? at1.x - 512 : at1.x;

        // first visible pixel
        int x_start = x < 0 ? -x : 0;

        // last visible pixel
        int x_end = (x + bw >= gba_screen_width) ? gba_screen_width - x : bw;

        x += x_start;

        uint8_t steps = at0.color_depth ? 2 : 1;

        uint8_t cols = one_d ? (size.width >> 3) * steps : 32;
        
        uint16_t* palette = cram + (at0.color_depth ? 0 : at2.palette_index << 4);
        
        if(at0.affine_enabled){
            uint16_t* group = (uint16_t*)(ppu->oam + (at1.affine_group << 0x05));

            int16_t pa = group[3];
            int16_t pb = group[7];
            int16_t pc = group[11];
            int16_t pd = group[15];

            int32_t dx = x_start - (bw >> 1);
            int32_t dy = y_start - (bh >> 1);
            int32_t src_x = dx * pa + dy * pb + (size.width << 7);
            int32_t src_y = dx * pc + dy * pd + (size.height << 7);

            for(; x_start < x_end; ++x_start, ++x, src_x += pa, src_y += pc){

                int32_t u = src_x >> 8;
                int32_t v = src_y >> 8;

                if((uint32_t)u >= size.width || (uint32_t)v >= size.height) continue;

                uint8_t tc = u >> 3;
                uint8_t tx = u & 7;

                uint8_t tr = v >> 3;
                uint8_t ty = v & 7;

                uint32_t tile_index = (at2.tile_index + (tr * cols) + (tc * steps)) & 0x3FF;

                if(bitmap && tile_index < 512) continue;

                uint8_t color_index = 0;

                if(at0.color_depth){
                    color_index = base_tile[(tile_index << 5) | (ty << 3) | tx];
                }
                else{
                    color_index = base_tile[(tile_index << 5) | (ty << 2) | (tx >> 1)];
                    color_index = (color_index >> ((tx & 1) ? 4 : 0)) & 15;
                }

                gba_ppu_obj_put_pixel(ppu,x,palette,color_index,at0.mode,at2.priority,at0.mosaic);
            }
        }
        else{
            bool hf = gba_bit(at1.v,12);
            bool vf = gba_bit(at1.v,13);

            uint8_t y_offset = vf ? size.height - 1 - y_start : y_start;

            uint8_t tr = y_offset >> 3;
            uint8_t ty = y_offset & 7;

            for(; x_start < x_end; ++x_start, ++x){

                int x_offset = hf ? size.width - 1 - x_start : x_start;

                uint8_t tc = x_offset >> 3;
                uint8_t tx = x_offset & 7;

                uint32_t tile_index = (at2.tile_index + (tr * cols) + (tc * steps)) & 0x3FF;

                if(bitmap && tile_index < 512) continue;

                uint8_t color_index = 0;

                if(at0.color_depth){
                    color_index = base_tile[(tile_index << 5) | (ty << 3) | tx];
                }
                else{
                    color_index = base_tile[(tile_index << 5) | (ty << 2) | (tx >> 1)];
                    color_index = (color_index >> ((tx & 1) ? 4 : 0)) & 15;
                }

                gba_ppu_obj_put_pixel(ppu,x,palette,color_index,at0.mode,at2.priority,at0.mosaic);
            }
        }
    }

    gba_ppu_obj_apply_mosaic_h(ppu);
}


static void gba_ppu_build_window_mask(gba_ppu_t* ppu,uint8_t* mask){
    
    gba_ppu_lcd_control_t* control = &ppu->lcd_control;
    
    if(!control->window0_enabled && !control->window1_enabled && !control->obj_window_enabled){
        memset(mask,0x3F,gba_screen_width);
        return;
    }

    // WIN0 > WIN1 > OBJ > OUT

    // OUT
    memset(mask,ppu->out_win_mask,gba_screen_width);

    // OBJ
    if(ppu->lcd_control.obj_window_enabled){
        for(int x = 0; x < gba_screen_width; ++x){
            if(ppu->obj_window[x]){
                mask[x] = ppu->obj_win_mask;
            }
        }
    }

    // WIN1
    if(ppu->lcd_control.window1_enabled){
        gba_ppu_win_rect_t* rect = ppu->win_rect + 1;

        uint8_t max_y = rect->max_y;
        if(max_y > gba_screen_height || rect->min_y > rect->max_y){
            max_y = gba_screen_height;
        }

        if(ppu->scanline >= rect->min_y && ppu->scanline < max_y){

            uint8_t max_x = rect->max_x;
            if(max_x > gba_screen_width || rect->min_x > rect->max_x){
                max_x = gba_screen_width;
            }

            for(int x = rect->min_x; x < max_x; ++x){
                mask[x] = ppu->win1_mask;
            }
        }
    }

    // WIN0
    if(ppu->lcd_control.window0_enabled){
        gba_ppu_win_rect_t* rect = ppu->win_rect + 0;

        uint8_t max_y = rect->max_y;
        if(max_y > gba_screen_height || rect->min_y > rect->max_y){
            max_y = gba_screen_height;
        }

        if(ppu->scanline >= rect->min_y && ppu->scanline < max_y){

            uint8_t max_x = rect->max_x;
            if(max_x > gba_screen_width || rect->min_x > rect->max_x){
                max_x = gba_screen_width;
            }

            for(int x = rect->min_x; x < max_x; ++x){
                mask[x] = ppu->win0_mask;
            }
        }
    }
}

static void gba_ppu_merge_mode0(gba_ppu_t* ppu){

    for(int p = 0; p < 4; ++p){
        if(ppu->lcd_control.obj_enabled){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){4,p};
        }
        if(ppu->lcd_control.bg0_enabled && ppu->bg_control[0].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){0,p};
        }
        if(ppu->lcd_control.bg1_enabled && ppu->bg_control[1].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){1,p};
        }
        if(ppu->lcd_control.bg2_enabled && ppu->bg_control[2].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){2,p};
        }
        if(ppu->lcd_control.bg3_enabled && ppu->bg_control[3].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){3,p};
        }
    }
}

static void gba_ppu_merge_mode1(gba_ppu_t* ppu){

    for(int p = 0; p < 4; ++p){
        if(ppu->lcd_control.obj_enabled){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){4,p};
        }
        if(ppu->lcd_control.bg0_enabled && ppu->bg_control[0].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){0,p};
        }
        if(ppu->lcd_control.bg1_enabled && ppu->bg_control[1].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){1,p};
        }
        if(ppu->lcd_control.bg2_enabled && ppu->bg_control[2].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){2,p};
        }
    }
}

static void gba_ppu_merge_mode2(gba_ppu_t* ppu){
    for(int p = 0; p < 4; ++p){
        if(ppu->lcd_control.obj_enabled){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){4,p};
        }
        if(ppu->lcd_control.bg2_enabled && ppu->bg_control[2].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){2,p};
        }
        if(ppu->lcd_control.bg3_enabled && ppu->bg_control[3].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){3,p};
        }
    }
}

static void gba_ppu_merge_bitmap(gba_ppu_t* ppu){
    for(int p = 0; p < 4; ++p){
        if(ppu->lcd_control.obj_enabled){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){4,p};
        }
        if(ppu->lcd_control.bg2_enabled && ppu->bg_control[2].priority == p){
            ppu->merge_order[ppu->merge_order_count++] = (gba_ppu_merge_order_t){2,p};
        }
    }
}

static void gba_ppu_merge_scanline(gba_ppu_t* ppu){

    uint16_t* pixel = ppu->screen + ppu->scanline * gba_screen_width;
    uint16_t backdrop = *(uint16_t*)ppu->cram;

    gba_ppu_ev_t ev = {
        .a = (ppu->ev.a > 16) ? 16 : ppu->ev.a,
        .b = (ppu->ev.b > 16) ? 16 : ppu->ev.b,
        .y = (ppu->ev.y > 16) ? 16 : ppu->ev.y
    };

    uint8_t masks[gba_screen_width] = {0};
    uint8_t* mask = masks;
    gba_ppu_build_window_mask(ppu,masks);

    for(int x = 0; x < gba_screen_width; ++x){

        uint16_t first_color = backdrop;
        uint16_t second_color = backdrop;
        
        uint8_t first_layer = 5;
        uint8_t second_layer = 5;
        
        bool first_semi_transparent = false;

        uint8_t found = 0;

        for(uint8_t j = 0; j < ppu->merge_order_count; ++j){
            
            gba_ppu_merge_order_t* order = ppu->merge_order + j;

            if(!(*mask & (1 << order->layer))) continue;

            uint16_t color = 0x8000;
            bool semi_transparent = false;

            if(order->layer == 4){
                gba_ppu_obj_pixel_t* objpx = ppu->obj_scanline + x;

                if(!objpx->opaque || objpx->priority != order->priority) continue;

                color = objpx->color;
                semi_transparent = objpx->semi_transparent;
            }
            else{
                color = ppu->bg_scanline[order->layer][x];

                if(color == 0x8000) continue;
            }

            if(found == 0){
                first_color = color;
                first_layer = order->layer;
                first_semi_transparent = semi_transparent;
                found = 1;
                if(ppu->special_effect.mode != gba_ppu_special_effect_alpha_blending && !semi_transparent) break;
            }
            else{
                second_color = color;
                second_layer = order->layer;
                found = 2;
                break;
            }
        }

        if((*mask & 0x20)){
            if(first_semi_transparent && (ppu->special_effect.v & (0x0100 << second_layer))){
                first_color = gba_ppu_alpha_blending(ev,first_color,second_color);
            }
            else if(ppu->special_effect.v & (0x0001 << first_layer)){
                switch(ppu->special_effect.mode){
                    case gba_ppu_special_effect_none:
                        break;
                    case gba_ppu_special_effect_alpha_blending:
                        if(found >= 1 && (ppu->special_effect.v & (0x0100 << second_layer))){
                            first_color = gba_ppu_alpha_blending(ev,first_color,second_color);
                        }
                        break;
                    case gba_ppu_special_effect_brightness:
                        first_color = gba_ppu_brightness(ev,first_color);
                        break;
                    case gba_ppu_special_effect_darkeness:
                        first_color = gba_ppu_darkness(ev,first_color);
                        break;
                }
            }
        }

        *pixel++ = first_color;
        ++mask;
    }
}


static void gba_ppu_render_scanline(gba_ppu_t* ppu){

    if(ppu->forced_blank_cycles > 0){
        
        --ppu->forced_blank_cycles;
        
        uint16_t* pixel = ppu->screen + ppu->scanline * gba_screen_width;

        for(int x = 0; x < gba_screen_width; ++x){
            *pixel++ = 0x7FFF;
        }

        return;

    }

    memset(ppu->obj_window,0x00,sizeof(ppu->obj_window));

    if(ppu->lcd_control.obj_enabled) gba_ppu_render_sprites(ppu);

    ppu->merge_order_count = 0;

    switch(ppu->lcd_control.bg_mode){
        case 0:
            if(ppu->lcd_control.bg0_enabled) gba_ppu_render_bg_text(ppu,0);
            if(ppu->lcd_control.bg1_enabled) gba_ppu_render_bg_text(ppu,1);
            if(ppu->lcd_control.bg2_enabled) gba_ppu_render_bg_text(ppu,2);
            if(ppu->lcd_control.bg3_enabled) gba_ppu_render_bg_text(ppu,3);
            gba_ppu_merge_mode0(ppu);
            break;
        case 1:
            if(ppu->lcd_control.bg0_enabled) gba_ppu_render_bg_text(ppu,0);
            if(ppu->lcd_control.bg1_enabled) gba_ppu_render_bg_text(ppu,1);
            if(ppu->lcd_control.bg2_enabled) gba_ppu_render_bg_affine(ppu,true);
            gba_ppu_merge_mode1(ppu);
            break;
        case 2:
            if(ppu->lcd_control.bg2_enabled) gba_ppu_render_bg_affine(ppu,true);
            if(ppu->lcd_control.bg3_enabled) gba_ppu_render_bg_affine(ppu,false);
            gba_ppu_merge_mode2(ppu);
            break;
        case 3:
            if(ppu->lcd_control.bg2_enabled) gba_ppu_render_bg_bitmap3(ppu);
            gba_ppu_merge_bitmap(ppu);
            break;
        case 4:
            if(ppu->lcd_control.bg2_enabled) gba_ppu_render_bg_bitmap4(ppu);
            gba_ppu_merge_bitmap(ppu);
            break;
        case 5:
            if(ppu->lcd_control.bg2_enabled) gba_ppu_render_bg_bitmap5(ppu);
            gba_ppu_merge_bitmap(ppu);
            break;
    }

    gba_ppu_merge_scanline(ppu);

    if(ppu->green_swap){
        uint16_t* line = ppu->screen + ppu->scanline * gba_screen_width;
        for(int x = 0; x < 240; x += 2){
            uint16_t a = line[x + 0];
            uint16_t b = line[x + 1];
            line[x + 0] = (a & 0x7C1F) | (b & 0x03E0);
            line[x + 1] = (b & 0x7C1F) | (a & 0x03E0);
        }
    }

}


static inline void gba_ppu_increment_affine(gba_ppu_t* ppu){

    if(!ppu->bg_control[2].mosaic_enabled || !ppu->bg_mosaic_size.height){
        ppu->bg2_affine.latch_x += (int16_t)ppu->bg2_affine.dmx.v;
        ppu->bg2_affine.latch_y += (int16_t)ppu->bg2_affine.dmy.v;
    }
    else{
        uint8_t mosaic_height = ppu->bg_mosaic_size.height + 1;
        if(ppu->scanline % mosaic_height == 0){
            ppu->bg2_affine.latch_x += (int16_t)ppu->bg2_affine.dmx.v * mosaic_height;
            ppu->bg2_affine.latch_y += (int16_t)ppu->bg2_affine.dmy.v * mosaic_height;
        }
    }

    if(!ppu->bg_control[3].mosaic_enabled || !ppu->bg_mosaic_size.height){
        ppu->bg3_affine.latch_x += (int16_t)ppu->bg3_affine.dmx.v;
        ppu->bg3_affine.latch_y += (int16_t)ppu->bg3_affine.dmy.v;
    }
    else{
        uint8_t mosaic_height = ppu->bg_mosaic_size.height + 1;
        if(ppu->scanline % mosaic_height == 0){
            ppu->bg3_affine.latch_x += (int16_t)ppu->bg3_affine.dmx.v * mosaic_height;
            ppu->bg3_affine.latch_y += (int16_t)ppu->bg3_affine.dmy.v * mosaic_height;
        }
    }
}

static inline void gba_ppu_reload_affine(gba_ppu_t* ppu){
    ppu->bg2_affine.latch_x = (int32_t)(ppu->bg2_affine.x.v << 0x04) >> 0x04;
    ppu->bg2_affine.latch_y = (int32_t)(ppu->bg2_affine.y.v << 0x04) >> 0x04;

    ppu->bg3_affine.latch_x = (int32_t)(ppu->bg3_affine.x.v << 0x04) >> 0x04;
    ppu->bg3_affine.latch_y = (int32_t)(ppu->bg3_affine.y.v << 0x04) >> 0x04;
}


void gba_ppu_hblank(gba_ppu_t* ppu){
    ppu->lcd_status.hblank_flag = true;

    if(ppu->lcd_status.hblank_irq_enabled){
        gba_interrupt_request(ppu->gba,gba_interrupt_lcd_hblank_flag);
    }

    if(ppu->scanline < gba_vblank_start_scanline){
        
        gba_ppu_render_scanline(ppu);

        gba_dma_trigger(&ppu->gba->dma,gba_dma_hblank_trigger);
    }

    gba_schedule_remove(ppu->gba,gba_event_ppu_hblank);
    gba_schedule_add(ppu->gba,gba_event_ppu_end_scanline,ppu->gba->cycle + 225);
}

void gba_ppu_end_scanline(gba_ppu_t* ppu){

    ++ppu->scanline;

    ppu->lcd_status.hblank_flag = false;

    if(ppu->dma_capture_latch && ppu->scanline >= 2 && ppu->scanline < gba_vblank_start_scanline + 2){
        gba_dma_trigger_channel(&ppu->gba->dma,3,gba_dma_video_capture_trigger);
    }

    if(ppu->scanline < gba_vblank_start_scanline){
        gba_ppu_increment_affine(ppu);
    }
    else if(ppu->scanline == gba_vblank_start_scanline){

        ppu->lcd_status.vblank_flag = true;

        gba_ppu_reload_affine(ppu);

        if(ppu->lcd_status.vblank_irq_enabled){
            gba_interrupt_request(ppu->gba,gba_interrupt_lcd_vblank_flag);
        }

        ++ppu->frame_count;
        
        gba_keypad_update_status(&ppu->gba->keypad);

        gba_dma_trigger(&ppu->gba->dma,gba_dma_vblank_trigger);

        gba_frame_timer_clock(&ppu->gba->frame_timer);

        if(ppu->handlers != NULL){
            gba_ppu_handler_t* handler = ppu->handlers;
            do{
                handler->callback(handler->userdata);
                handler = handler->next;
            }while(handler != NULL);
        }
    }
    else if(ppu->scanline == gba_vblank_start_scanline + 2){
        gba_dma_channel_t* channel = ppu->gba->dma.channel + 3;
        ppu->dma_capture_latch = channel->control.enabled && channel->control.trigger == gba_dma_video_capture_trigger;
    }
    else if(ppu->scanline == gba_scanlines - 1){
        ppu->lcd_status.vblank_flag = false;
    }
    else if(ppu->scanline >= gba_scanlines){
        ppu->scanline = 0;
    }

    if(ppu->scanline == ppu->lcd_status.lyc){

        ppu->lcd_status.lyc_flag = true;

        if(ppu->lcd_status.lyc_irq_enabled){
            gba_interrupt_request(ppu->gba,gba_interrupt_lcd_lyc_flag);
        }
    }
    else{
        ppu->lcd_status.lyc_flag = false;
    }

    gba_schedule_remove(ppu->gba,gba_event_ppu_end_scanline);
    gba_schedule_add(ppu->gba,gba_event_ppu_hblank,ppu->gba->cycle + 1007);
}


static inline void gba_ppu_write_lcd_control_lsb(gba_ppu_t* ppu,uint8_t value){
    gba_ppu_lcd_control_t* control = &ppu->lcd_control;
    control->bg_mode = value & 0x07;
    control->frame_select = (value & 0x10) != 0x00;
    control->hblank_interval_free = (value & 0x20) != 0x00;
    control->obj_vram_mapping = (value & 0x40) != 0x00;

    bool old_forced_blank = control->forced_blank;
    control->forced_blank = (value & 0x80) != 0x00;

    if(!old_forced_blank && control->forced_blank && ppu->scanline < gba_vblank_start_scanline){
        ppu->forced_blank_cycles = 2;
    }
}

static inline uint8_t gba_ppu_read_lcd_control_lsb(gba_ppu_t* ppu){
    gba_ppu_lcd_control_t* control = &ppu->lcd_control;
    return (
        (control->bg_mode & 0x07) |
        // TODO: CGB mode
        (control->frame_select ? 0x10 : 0x00) |
        (control->hblank_interval_free ? 0x20 : 0x00) |
        (control->obj_vram_mapping ? 0x40 : 0x00) |
        (control->forced_blank ? 0x80 : 0x00)
    );
}

static inline void gba_ppu_write_lcd_control_msb(gba_ppu_t* ppu,uint8_t value){
    gba_ppu_lcd_control_t* control = &ppu->lcd_control;
    control->bg0_enabled = (value & 0x01) != 0x00;
    control->bg1_enabled = (value & 0x02) != 0x00;
    control->bg2_enabled = (value & 0x04) != 0x00;
    control->bg3_enabled = (value & 0x08) != 0x00;
    control->obj_enabled = (value & 0x10) != 0x00;
    control->window0_enabled = (value & 0x20) != 0x00;
    control->window1_enabled = (value & 0x40) != 0x00;
    control->obj_window_enabled = (value & 0x80) != 0x00;
}

static inline uint8_t gba_ppu_read_lcd_control_msb(gba_ppu_t* ppu){
    gba_ppu_lcd_control_t* control = &ppu->lcd_control;
    return (
        (control->bg0_enabled ? 0x01 : 0x00) |
        (control->bg1_enabled ? 0x02 : 0x00) |
        (control->bg2_enabled ? 0x04 : 0x00) |
        (control->bg3_enabled ? 0x08 : 0x00) |
        (control->obj_enabled ? 0x10 : 0x00) |
        (control->window0_enabled ? 0x20 : 0x00) |
        (control->window1_enabled ? 0x40 : 0x00) |
        (control->obj_window_enabled ? 0x80 : 0x00)
    );
}


static inline void gba_ppu_write_lcd_status_lsb(gba_ppu_t* ppu,uint8_t value){
    gba_ppu_lcd_status_t* status = &ppu->lcd_status;
    status->vblank_irq_enabled = (value & 0x08) != 0x00;
    status->hblank_irq_enabled = (value & 0x10) != 0x00;
    status->lyc_irq_enabled = (value & 0x20) != 0x00;
}

static inline uint8_t gba_ppu_read_lcd_status_lsb(gba_ppu_t* ppu){
    gba_ppu_lcd_status_t* status = &ppu->lcd_status;
    return (
        (status->vblank_flag ? 0x01 : 0x00) |
        (status->hblank_flag ? 0x02 : 0x00) |
        (status->lyc_flag ? 0x04 : 0x00) |
        (status->vblank_irq_enabled ? 0x08 : 0x00) |
        (status->hblank_irq_enabled ? 0x10 : 0x00) |
        (status->lyc_irq_enabled ? 0x20 : 0x00)
    );
}

static inline void gba_ppu_write_lcd_status_msb(gba_ppu_t* ppu,uint8_t value){
    gba_ppu_lcd_status_t* status = &ppu->lcd_status;
    status->lyc = value;
}

static inline uint8_t gba_ppu_read_lcd_status_msb(gba_ppu_t* ppu){
    gba_ppu_lcd_status_t* status = &ppu->lcd_status;
    return status->lyc;
}


static inline void gba_ppu_write_bg_control_lsb(gba_ppu_bg_control_t* control,uint8_t value){
    control->priority = value & 0x03;
    control->tile_base_block = (value >> 0x02) & 0x03;
    control->unused = (value >> 0x04) & 0x03;
    control->mosaic_enabled = (value & 0x40) != 0x00;
    control->color_depth = (value & 0x80) != 0x00;
}

static inline uint8_t gba_ppu_read_bg_control_lsb(gba_ppu_bg_control_t* control){
    return (
        (control->priority & 0x03) |
        ((control->tile_base_block & 0x03) << 0x02) |
        ((control->unused & 0x03) << 0x04) |
        (control->mosaic_enabled ? 0x40 : 0x00) |
        (control->color_depth ? 0x80 : 0x00)
    );
}

static inline void gba_ppu_write_bg_control_msb(gba_ppu_bg_control_t* control,uint8_t value){
    control->map_base_block = value & 0x1F;
    control->wraparound = (value & 0x20) != 0x00;
    control->map_size = (value >> 0x06) & 0x03;
}

static inline uint8_t gba_ppu_read_bg_control_msb(gba_ppu_bg_control_t* control){
    return (
        (control->map_base_block & 0x1F) |
        (control->wraparound ? 0x20 : 0x00) |
        ((control->map_size & 0x03) << 0x06)
    );
}


static inline void gba_ppu_write_affine_x(gba_ppu_affine_t* affine,uint8_t index,uint8_t value){
    affine->x.b[index] = value;
    affine->x.v &= 0x0FFFFFFF;
    affine->latch_x = (int32_t)(affine->x.v << 0x04) >> 0x04;
}

static inline void gba_ppu_write_affine_y(gba_ppu_affine_t* affine,uint8_t index,uint8_t value){
    affine->y.b[index] = value;
    affine->y.v &= 0x0FFFFFFF;
    affine->latch_y = (int32_t)(affine->y.v << 0x04) >> 0x04;
}


static inline void gba_ppu_write_mosaic_size(gba_ppu_mosaic_size_t* mosaic,uint8_t value){
    mosaic->width = (value >> 0x00) & 0x0F;
    mosaic->height = (value >> 0x04) & 0x0F;
}

static inline uint8_t gba_ppu_read_mosaic_size(gba_ppu_mosaic_size_t* mosaic){
    return (
        ((mosaic->width & 0x0F) << 0x00) |
        ((mosaic->height & 0x0F) << 0x04)
    );
}


void gba_ppu_write_register_raw(gba_ppu_t* ppu,uint8_t value,uint32_t address){

    switch(address){
        // LCD Control
        case 0x04000000: gba_ppu_write_lcd_control_lsb(ppu,value); break;
        case 0x04000001: gba_ppu_write_lcd_control_msb(ppu,value); break;
        // Green Swap
        case 0x04000002: ppu->green_swap = (value & 0x01) != 0x00; break;
        case 0x04000003: break;

        // LCD Status
        case 0x04000004: gba_ppu_write_lcd_status_lsb(ppu,value); break;
        case 0x04000005: gba_ppu_write_lcd_status_msb(ppu,value); break;
        // VCounter
        case 0x04000006: break;
        case 0x04000007: break;

        // BG0 Control
        case 0x04000008: gba_ppu_write_bg_control_lsb(ppu->bg_control + 0,value); break;
        case 0x04000009: gba_ppu_write_bg_control_msb(ppu->bg_control + 0,value & ~0x20); break;
        // BG1 Control
        case 0x0400000A: gba_ppu_write_bg_control_lsb(ppu->bg_control + 1,value); break;
        case 0x0400000B: gba_ppu_write_bg_control_msb(ppu->bg_control + 1,value & ~0x20); break;

        // BG2 Control
        case 0x0400000C: gba_ppu_write_bg_control_lsb(ppu->bg_control + 2,value); break;
        case 0x0400000D: gba_ppu_write_bg_control_msb(ppu->bg_control + 2,value); break;
        // BG3 Control
        case 0x0400000E: gba_ppu_write_bg_control_lsb(ppu->bg_control + 3,value); break;
        case 0x0400000F: gba_ppu_write_bg_control_msb(ppu->bg_control + 3,value); break;
        
        // BG0 X Scrolling
        case 0x04000010: ppu->bg_scroll[0].x.b[0] = value; break;
        case 0x04000011: ppu->bg_scroll[0].x.b[1] = value & 0x01; break;
        // BG0 Y Scrolling
        case 0x04000012: ppu->bg_scroll[0].y.b[0] = value; break;
        case 0x04000013: ppu->bg_scroll[0].y.b[1] = value & 0x01; break;

        // BG1 X Scrolling
        case 0x04000014: ppu->bg_scroll[1].x.b[0] = value; break;
        case 0x04000015: ppu->bg_scroll[1].x.b[1] = value & 0x01; break;
        // BG1 Y Scrolling
        case 0x04000016: ppu->bg_scroll[1].y.b[0] = value; break;
        case 0x04000017: ppu->bg_scroll[1].y.b[1] = value & 0x01; break;

        // BG2 X Scrolling
        case 0x04000018: ppu->bg_scroll[2].x.b[0] = value; break;
        case 0x04000019: ppu->bg_scroll[2].x.b[1] = value & 0x01; break;
        // BG2 Y Scrolling
        case 0x0400001A: ppu->bg_scroll[2].y.b[0] = value; break;
        case 0x0400001B: ppu->bg_scroll[2].y.b[1] = value & 0x01; break;

        // BG3 X Scrolling
        case 0x0400001C: ppu->bg_scroll[3].x.b[0] = value; break;
        case 0x0400001D: ppu->bg_scroll[3].x.b[1] = value & 0x01; break;
        // BG3 Y Scrolling
        case 0x0400001E: ppu->bg_scroll[3].y.b[0] = value; break;
        case 0x0400001F: ppu->bg_scroll[3].y.b[1] = value & 0x01; break;

        // BG2 DX
        case 0x04000020: ppu->bg2_affine.dx.b[0] = value; break;
        case 0x04000021: ppu->bg2_affine.dx.b[1] = value; break;
        // BG2 DMX
        case 0x04000022: ppu->bg2_affine.dmx.b[0] = value; break;
        case 0x04000023: ppu->bg2_affine.dmx.b[1] = value; break;

        // BG2 DY
        case 0x04000024: ppu->bg2_affine.dy.b[0] = value; break;
        case 0x04000025: ppu->bg2_affine.dy.b[1] = value; break;
        // BG2 DMY
        case 0x04000026: ppu->bg2_affine.dmy.b[0] = value; break;
        case 0x04000027: ppu->bg2_affine.dmy.b[1] = value; break;

        // BG2 X
        case 0x04000028: case 0x04000029: case 0x0400002A: case 0x0400002B:
            gba_ppu_write_affine_x(&ppu->bg2_affine,address & 0x03,value);
            break;

        // BG2 Y
        case 0x0400002C: case 0x0400002D: case 0x0400002E: case 0x0400002F:
            gba_ppu_write_affine_y(&ppu->bg2_affine,address & 0x03,value);
            break;

        // BG3 DX
        case 0x04000030: ppu->bg3_affine.dx.b[0] = value; break;
        case 0x04000031: ppu->bg3_affine.dx.b[1] = value; break;
        // BG3 DMX
        case 0x04000032: ppu->bg3_affine.dmx.b[0] = value; break;
        case 0x04000033: ppu->bg3_affine.dmx.b[1] = value; break;
        
        // BG3 DY
        case 0x04000034: ppu->bg3_affine.dy.b[0] = value; break;
        case 0x04000035: ppu->bg3_affine.dy.b[1] = value; break;
        // BG3 DMY
        case 0x04000036: ppu->bg3_affine.dmy.b[0] = value; break;
        case 0x04000037: ppu->bg3_affine.dmy.b[1] = value; break;

        // BG3 X
        case 0x04000038: case 0x04000039: case 0x0400003A: case 0x0400003B:
            gba_ppu_write_affine_x(&ppu->bg3_affine,address & 0x03,value);
            break;

        // BG3 Y
        case 0x0400003C: case 0x0400003D: case 0x0400003E: case 0x0400003F:
            gba_ppu_write_affine_y(&ppu->bg3_affine,address & 0x03,value);
            break;

        // Window0 Horizontal
        case 0x04000040: ppu->win_rect[0].max_x = value; break;
        case 0x04000041: ppu->win_rect[0].min_x = value; break;
        // Window1 Horizontal
        case 0x04000042: ppu->win_rect[1].max_x = value; break;
        case 0x04000043: ppu->win_rect[1].min_x = value; break;

        // Window0 Vertical
        case 0x04000044: ppu->win_rect[0].max_y = value; break;
        case 0x04000045: ppu->win_rect[0].min_y = value; break;
        // Window1 Vertical
        case 0x04000046: ppu->win_rect[1].max_y = value; break;
        case 0x04000047: ppu->win_rect[1].min_y = value; break;

        // Window0 Inside Control
        case 0x04000048: ppu->win0_mask = value & 0x3F; break;
        // Window1 Inside Control
        case 0x04000049: ppu->win1_mask = value & 0x3F; break;
        // Outside Window Control
        case 0x0400004A: ppu->out_win_mask = value & 0x3F; break;
        // Object Window Control
        case 0x0400004B: ppu->obj_win_mask = value & 0x3F; break;

        // Mosaic Size
        case 0x0400004C: gba_ppu_write_mosaic_size(&ppu->bg_mosaic_size,value); break;
        case 0x0400004D: gba_ppu_write_mosaic_size(&ppu->obj_mosaic_size,value); break;
        case 0x0400004E: break;
        case 0x0400004F: break;

        // Special Effect
        case 0x04000050: ppu->special_effect.b[0] = value; break;
        case 0x04000051: ppu->special_effect.b[1] = value & 0x3F; break;
        // Alpha Blending
        case 0x04000052: ppu->ev.a = value & 0x1F; break;
        case 0x04000053: ppu->ev.b = value & 0x1F; break;
        
        // Brightness
        case 0x04000054: ppu->ev.y = value & 0x1F; break;
        case 0x04000055: break;
        case 0x04000056: break;
        case 0x04000057: break;
    }
}

uint8_t gba_ppu_read_register_raw(gba_ppu_t* ppu,uint32_t address){
    
    uint8_t value = ppu->gba->memory.bus.b[address & 0x03];

    switch(address){
        // LCD Control
        case 0x04000000: value = gba_ppu_read_lcd_control_lsb(ppu); break;
        case 0x04000001: value = gba_ppu_read_lcd_control_msb(ppu); break;
        // Green Swap
        case 0x04000002: value = ppu->green_swap ? 0x01 : 0x00; break;
        case 0x04000003: value = 0x00; break;
        // LCD Status
        case 0x04000004: value = gba_ppu_read_lcd_status_lsb(ppu); break;
        case 0x04000005: value = gba_ppu_read_lcd_status_msb(ppu); break;
        // VCounter
        case 0x04000006: value = ppu->scanline; break;
        case 0x04000007: value = 0x00; break;

        // BG0 Control
        case 0x04000008: value = gba_ppu_read_bg_control_lsb(ppu->bg_control + 0); break;
        case 0x04000009: value = gba_ppu_read_bg_control_msb(ppu->bg_control + 0); break;
        // BG1 Control
        case 0x0400000A: value = gba_ppu_read_bg_control_lsb(ppu->bg_control + 1); break;
        case 0x0400000B: value = gba_ppu_read_bg_control_msb(ppu->bg_control + 1); break;
        // BG2 Control
        case 0x0400000C: value = gba_ppu_read_bg_control_lsb(ppu->bg_control + 2); break;
        case 0x0400000D: value = gba_ppu_read_bg_control_msb(ppu->bg_control + 2); break;
        // BG3 Control
        case 0x0400000E: value = gba_ppu_read_bg_control_lsb(ppu->bg_control + 3); break;
        case 0x0400000F: value = gba_ppu_read_bg_control_msb(ppu->bg_control + 3); break;

        // Window0 Inside Control
        case 0x04000048: value = ppu->win0_mask & 0x3F; break;
        // Window1 Inside Control
        case 0x04000049: value = ppu->win1_mask & 0x3F; break;
        // Outside Window Control
        case 0x0400004A: value = ppu->out_win_mask & 0x3F; break;
        // Object Window Control
        case 0x0400004B: value = ppu->obj_win_mask & 0x3F; break;

        // Special Effect
        case 0x04000050: value = ppu->special_effect.b[0]; break;
        case 0x04000051: value = ppu->special_effect.b[1] & 0x3F; break;
        // Alpha Blending
        case 0x04000052: value = ppu->ev.a & 0x1F; break;
        case 0x04000053: value = ppu->ev.b & 0x1F; break;
    }
    
    return value;
}



void gba_ppu_write_cram_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address){
    address &= gba_cram_address_mask;
    address &= ~0x01;

    ppu->cram[address | 0x00] = value;
    ppu->cram[address | 0x01] = value;
}

gba_word_t gba_ppu_read_cram_byte(gba_ppu_t* ppu,uint32_t address){
    address &= gba_cram_address_mask;

    gba_word_t value = {0};

    value.b[0] = ppu->cram[address];
    value.b[1] = value.b[0];
    value.b[2] = value.b[0];
    value.b[3] = value.b[0];

    return value;
}


void gba_ppu_write_cram_halfword(gba_ppu_t* ppu,gba_halfword_t value,uint32_t address){
    address &= gba_cram_address_mask;
    address &= ~0x01;

    ppu->cram[address | 0x00] = value.b[0];
    ppu->cram[address | 0x01] = value.b[1];
}

gba_word_t gba_ppu_read_cram_halfword(gba_ppu_t* ppu,uint32_t address){
    address &= gba_cram_address_mask;
    address &= ~0x01;

    gba_word_t value = {0};

    value.b[0] = ppu->cram[address | 0x00];
    value.b[1] = ppu->cram[address | 0x01];
    value.b[2] = value.b[0];
    value.b[3] = value.b[1];

    return value;
}


void gba_ppu_write_cram_word(gba_ppu_t* ppu,gba_word_t value,uint32_t address){
    address &= gba_cram_address_mask;
    address &= ~0x03;

    ppu->cram[address | 0x00] = value.b[0];
    ppu->cram[address | 0x01] = value.b[1];
    ppu->cram[address | 0x02] = value.b[2];
    ppu->cram[address | 0x03] = value.b[3];
}

gba_word_t gba_ppu_read_cram_word(gba_ppu_t* ppu,uint32_t address){
    address &= gba_cram_address_mask;
    address &= ~0x03;

    gba_word_t value = {0};

    value.b[0] = ppu->cram[address | 0x00];
    value.b[1] = ppu->cram[address | 0x01];
    value.b[2] = ppu->cram[address | 0x02];
    value.b[3] = ppu->cram[address | 0x03];

    return value;
}



void gba_ppu_write_vram_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address){
    address &= gba_vram_address_mask;
    address &= ~0x01;
    
    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    if((address < 0x10000) || (ppu->lcd_control.bg_mode >= 3 && address < 0x14000)){

        ppu->vram[address | 0x00] = value;
        ppu->vram[address | 0x01] = value;
    }
}

gba_word_t gba_ppu_read_vram_byte(gba_ppu_t* ppu,uint32_t address){
    address &= gba_vram_address_mask;
    
    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    gba_word_t value = {0};

    value.b[0] = ppu->vram[address];
    value.b[1] = value.b[0];
    value.b[2] = value.b[0];
    value.b[3] = value.b[0];

    return value;
}


void gba_ppu_write_vram_halfword(gba_ppu_t* ppu,gba_halfword_t value,uint32_t address){
    address &= gba_vram_address_mask;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    address &= ~0x01;

    ppu->vram[address | 0x00] = value.b[0];
    ppu->vram[address | 0x01] = value.b[1];
}

gba_word_t gba_ppu_read_vram_halfword(gba_ppu_t* ppu,uint32_t address){
    address &= gba_vram_address_mask;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    address &= ~0x01;

    gba_word_t value = {0};

    value.b[0] = ppu->vram[address | 0x00];
    value.b[1] = ppu->vram[address | 0x01];
    value.b[2] = value.b[0];
    value.b[3] = value.b[1];

    return value;
}


void gba_ppu_write_vram_word(gba_ppu_t* ppu,gba_word_t value,uint32_t address){
    address &= gba_vram_address_mask;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    address &= ~0x03;

    ppu->vram[address | 0x00] = value.b[0];
    ppu->vram[address | 0x01] = value.b[1];
    ppu->vram[address | 0x02] = value.b[2];
    ppu->vram[address | 0x03] = value.b[3];
}

gba_word_t gba_ppu_read_vram_word(gba_ppu_t* ppu,uint32_t address){
    address &= gba_vram_address_mask;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    address &= ~0x03;

    gba_word_t value = {0};

    value.b[0] = ppu->vram[address | 0x00];
    value.b[1] = ppu->vram[address | 0x01];
    value.b[2] = ppu->vram[address | 0x02];
    value.b[3] = ppu->vram[address | 0x03];

    return value;
}



void gba_ppu_write_oam_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address){
    gba_unused(ppu);
    gba_unused(value);
    gba_unused(address);

    // 8-bit writes to OAM are ignored
}

void gba_ppu_write_oam_halfword(gba_ppu_t* ppu,gba_halfword_t value,uint32_t address){
    address &= gba_oam_address_mask;
    address &= ~0x01;

    ppu->oam[address | 0x00] = value.b[0];
    ppu->oam[address | 0x01] = value.b[1];
}

void gba_ppu_write_oam_word(gba_ppu_t* ppu,gba_word_t value,uint32_t address){
    address &= gba_oam_address_mask;
    address &= ~0x03;

    ppu->oam[address | 0x00] = value.b[0];
    ppu->oam[address | 0x01] = value.b[1];
    ppu->oam[address | 0x02] = value.b[2];
    ppu->oam[address | 0x03] = value.b[3];
}


gba_word_t gba_ppu_read_oam(gba_ppu_t* ppu,uint32_t address){
    address &= gba_oam_address_mask;
    address &= ~0x03;

    gba_word_t value = {0};

    value.b[0] = ppu->oam[address | 0x00];
    value.b[1] = ppu->oam[address | 0x01];
    value.b[2] = ppu->oam[address | 0x02];
    value.b[3] = ppu->oam[address | 0x03];

    return value;
}



void gba_ppu_reset(gba_ppu_t* ppu){

    memset(&ppu->lcd_control,0x00,sizeof(ppu->lcd_control));

    ppu->green_swap = false;

    memset(&ppu->lcd_status,0x00,sizeof(ppu->lcd_status));

    memset(&ppu->bg_control,0x00,sizeof(ppu->bg_control));

    memset(&ppu->bg_scroll,0x00,sizeof(ppu->bg_scroll));
    
    memset(&ppu->bg2_affine,0x00,sizeof(ppu->bg2_affine));
    memset(&ppu->bg3_affine,0x00,sizeof(ppu->bg3_affine));
    
    memset(&ppu->win_rect,0x00,sizeof(ppu->win_rect));

    ppu->win0_mask = 0x00;
    ppu->win1_mask = 0x00;
    ppu->obj_win_mask = 0x00;
    ppu->out_win_mask = 0x00;

    memset(&ppu->bg_mosaic_size,0x00,sizeof(ppu->bg_mosaic_size));
    memset(&ppu->obj_mosaic_size,0x00,sizeof(ppu->obj_mosaic_size));

    ppu->special_effect.v = 0x00;

    memset(&ppu->ev,0x00,sizeof(ppu->ev));

    memset(ppu->cram,0x00,sizeof(ppu->cram));
    memset(ppu->vram,0x00,sizeof(ppu->vram));
    memset(ppu->oam,0x00,sizeof(ppu->oam));

    ppu->dma_capture_latch = false;
    ppu->forced_blank_cycles = 0;

    memset(ppu->bg_scanline,0x00,sizeof(ppu->bg_scanline));
    
    memset(ppu->obj_scanline,0x00,sizeof(ppu->obj_scanline));
    memset(ppu->obj_window,0x00,sizeof(ppu->obj_window));

    memset(ppu->merge_order,0x00,sizeof(ppu->merge_order));
    ppu->merge_order_count = 0;

    memset(ppu->screen,0x00,sizeof(ppu->screen));

    ppu->frame_count = 0;

    ppu->scanline = 225;
    ppu->lcd_status.vblank_flag = true;
    ppu->lcd_status.hblank_flag = true;
    gba_schedule_add(ppu->gba,gba_event_ppu_end_scanline,ppu->gba->cycle + 1007);
}