#pragma once

#include <gui/utils/utils.hpp>
#include <gui/file_dialog/file_save_dialog.hpp>

class gb_tile_viewer_t {
private:
    enum{
        min_size = 2,
        max_size = 128,
        
        texture_min_size = min_size * gb_tile_size,
        texture_max_size = max_size * gb_tile_size,

        texture_access = SDL_TEXTUREACCESS_STREAMING,
        texture_format = SDL_PIXELFORMAT_RGB24,
        texture_bytes_per_pixel = SDL_BYTESPERPIXEL(texture_format),

        tooltip_tile_scale = 8,
        palette_scale = 2,

        data_capacity = max_size * max_size * 16
    };

    enum{
        layout_8x8,
        layout_8x16,
        layout_16x16
    };

    gb_t* gb = nullptr;

    file_save_dialog_t file_save;

    SDL_Texture* texture = nullptr;

    bool cgb_mode = false;

    std::array<uint8_t,gb_tile_viewer_t::data_capacity> data;
    size_t data_length = 0;

    bool obj_palette_selected = false;
    uint8_t palette_index = 0;
    bg_palette_t bg_palette;
    obj_palette_t obj_palette;

    int current_memory_type = 0;
    int current_layout = 0;

    size_t address_offset = 0;

    float input_scalar_width = 0.0f;

    float scale = image_min_scale;

    int columns = gb_tile_viewer_t::min_size;
    int rows = gb_tile_viewer_t::min_size;
    
    bool show_tile_grid = false;

    ImVec2 texture_size = {};
    ImVec2 texture_uv0 = {};
    ImVec2 texture_uv1 = {};

    uint32_t grid_color = 0;
    uint32_t border_hovered_color = 0;

    gb_ppu_handler_t ppu_handler = {
        .callback = ppu_callback,
        .userdata = this,
        .scanline = gb_vblank_scanline,
        .cycle = 0,
        .next = nullptr
    };

    bool open = false;

    static void ppu_callback(void* userdata);
    static void file_save_callback(void* userdata,std::filesystem::path path);

    void render_layout8x8(uint8_t* pixels,int pitch,const gb_rgb_t* colors) noexcept;
    void render_layout8x16(uint8_t* pixels,int pitch,const gb_rgb_t* colors) noexcept;
    void render_layout16x16(uint8_t* pixels,int pitch,const gb_rgb_t* colors) noexcept;
    void update_texture() noexcept;

    void update_texture_size() noexcept;
    void update_texture_uv() noexcept;
    void update_data_length() noexcept;
    void update_address_offset() noexcept;

    void event();

    void render_palette();
    void render_grid(ImVec2 start,ImVec2 end);
    void render_tile_tooltip(int row,int column);
    
public:
    void init(gb_t* _gb,SDL_Renderer* _renderer);
    void uninit();

    void render();

    void clear();
    
    void set_open(bool _open) noexcept;

    bool get_open() const noexcept {
        return open;
    }
};