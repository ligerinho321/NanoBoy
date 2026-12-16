#pragma once

#include <gui/console/console.hpp>

#include <gui/debug/gba/debugger.hpp>
#include <gui/debug/gba/memory_viewer.hpp>
#include <gui/debug/gba/tilemap_viewer.hpp>
#include <gui/debug/gba/palette_viewer.hpp>
#include <gui/debug/gba/wave_form.hpp>

class gba_console_t : public console_t {
private:
    gba_t* gba = nullptr;

    gba_debugger_t debugger;
    gba_memory_viewer_t memory_viewer;
    gba_tilemap_viewer_t tilemap_viewer;
    gba_palette_viewer_t palette_viewer;
    gba_wave_form_t wave_form;
    
    uint32_t rgba_lut[32768] = {0};

    static void keypad_callback(void* data,uint8_t* status);

    void init_rgba_lut();
    
public:
    gba_console_t(nanoboy_t* _nanoboy);
    
    ~gba_console_t();
    
    void create_screen_texture() override;
    void update_screen_texture() override;

    bool take_screenshot(const char* path) override;
    
    bool insert_cartridge(const char* path) override;
    bool insert_cartridge_from_memory(uint8_t* rom,size_t length) override;
    void remove_cartridge() override;

    void increase_speed() override;
    void decrease_speed() override;
    void set_speed(float speed) override;
    float get_speed() override;
    void pause() override;
    bool paused() override;
    void reset() override;

    void save_ram(const char* path) override;
    void load_ram(const char* path) override;

    void save_rtc(const char* path) override;
    void load_rtc(const char* path) override;

    void save_cheats(const char* path) override;
    void load_cheats(const char* path) override;
    
    bool savestate_serialize(const char* path) override;
    bool savestate_deserialize(const char* path) override;
    bool savestate_get_info(const char* path,console_savestate_info_t* info) override;

    void set_rewind_enabled(bool enabled) override;    
    void set_rewind_capacity(uint32_t capacity) override;
    void set_rewind_recording_interval(uint32_t interval) override;
    void set_rewind_frame_time(float time) override;
    bool start_rewind() override;
    bool end_rewind() override;
    
    void enable_interframe_blending(bool enabled) override {
        emu_unused(enabled);
    }


    size_t read_samples(uint8_t* data,int len) override {
        return ring_buffer_read(&gba->apu.ring_buffer,data,len);
    }
    

    void open_debugger() override {
        debugger.set_open(true);
    }

    void open_register_viewer() override {

    }

    void open_event_viewer() override {

    }

    void open_memory_viewer() override {
        memory_viewer.set_open(true);
    }

    void open_tilemap_viewer() override {
        tilemap_viewer.set_open(true);
    }

    void open_tile_viewer() override {

    }

    void open_object_viewer() override {

    }

    void open_palette_viewer() override {
        palette_viewer.set_open(true);
    }

    void open_wave_form() override {
        wave_form.set_open(true);
    }

    
    void open_cheats() override {

    }
    
    
    bool cartridge_inserted() const noexcept override {
        return gba->cartridge_inserted;
    }

    float fps() const noexcept override {
        return gba->frame_timer.fps;
    }

    int screen_width() const noexcept override {
        return gba_screen_width;
    }

    int screen_height() const noexcept override {
        return gba_screen_height;
    }

    int screen_bytes_per_pixel() const noexcept override {
        return 4;
    }

    int screen_pitch() const noexcept override {
        return screen_width() * screen_bytes_per_pixel();
    }

    int screen_length() const noexcept override {
        return screen_pitch() * screen_height();
    }

    int type() const noexcept override {
        return console_gba;
    }

    void* data() noexcept override {
        return gba;
    }

    
    void execute_frame() override;
    
    void render_imgui_windows() override;
};