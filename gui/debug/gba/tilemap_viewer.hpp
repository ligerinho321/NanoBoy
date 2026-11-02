#pragma once

#include <gui/utils/utils.hpp>
#include <gui/file_dialog/file_save_dialog.hpp>
#include <gui/debug/gba/palette_panel.hpp>

class gba_tilemap_viewer_t {
private:
    enum{
        background_count = 4,
        texture_width = 1024,
        texture_height = 1024,
        texture_format = SDL_PIXELFORMAT_RGBA32,
        texture_bytes_per_pixel = SDL_BYTESPERPIXEL(texture_format),
        texture_access = SDL_TEXTUREACCESS_STREAMING
    };

    gba_t* gba = nullptr;

    file_save_dialog_t file_save;

    SDL_Texture* backgrounds[background_count] = {};

    ImVec2 bg_size[4];
    ImVec2 bg_uv1[4];

    float input_scalar_width = 0;
    
    float scale = image_min_scale;

    bool show_tile_grid = false;
    bool show_scroll_overlay = false;

    uint8_t bg_mode = 0;
    uint8_t frame_select = 0;
    gba_ppu_bg_control_t bg_control[4] = {};
    gba_ppu_bg_scroll_t bg_scroll[4] = {};
    gba_palette_panel_t bg_palette;
    uint8_t vram[gba_vram_length] = {};

    gba_ppu_handler_t ppu_handler = {
        .callback = ppu_callback,
        .userdata = this,
        .scanline = gba_vblank_start_scanline,
        .cycle = 0,
        .next = nullptr
    };

    bool open = false;

    static void file_save_callback(void* userdata,std::filesystem::path path);
    static void ppu_callback(void* userdata);

    void update_tilemap(uint8_t index);

    template<bool bpp8>
    void update_piece_tilemap(uint8_t* pixels,int pitch,uint32_t map_base_address,uint32_t tile_base_address);

    void update_affine_tilemap(uint8_t index);

    void update_bitmap_mode3();
    void update_bitmap_mode4();
    void update_bitmap_mode5();

    void event();

public:
    void init(gba_t* _gba,SDL_Renderer* renderer);
    void uninit();

    void render();

    void clear();

    void set_open(bool _open) noexcept;

    bool get_open() const noexcept {
        return open;
    }
};