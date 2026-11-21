#pragma once

#include <gui/utils/utils.hpp>

class gba_debugger_t {
private:

    gba_t* gba = nullptr;

    bool request_open_breakpoint_popup = false;
    
    bool breakpoint_popup_open = false;
    
    bool breakpoint_popup_edit = false;
    
    ImVec2 breakpoint_popup_start_pos;
    ImVec2 breakpoint_popup_min_size;
    ImVec2 breakpoint_popup_max_size;
    
    size_t breakpoint_max_address;
    float breakpoint_max_address_text_width;
    char breakpoint_max_address_text[32];

    gba_breakpoint_t temp_breakpoint;

    std::list<gba_breakpoint_t*> breakpoints;

    gba_breakpoint_t* breakpoint_selected = nullptr;

    bool show_byte_code = false;
    bool use_lower_case = false;
    
    bool open = false;

    void add_breakpoint();
    void edit_breakpoint();
    void delete_breakpoint();

    void update_breakpoint_popup_size_constraints();
    void update_breakpoint_max_address();

    void open_breakpoint_popup(bool edit);

    void render_breakpoint_popup();
    void render_breakpoints();

    const char* get_cpu_mode_string(uint8_t mode);

    void render_registers();
    void render_flags();
    void render_ppu_timing();
    void render_disassembly();

public:
    void init(gba_t* _gba);
    void uninit();

    void render();

    void clear();
    
    void set_open(bool _open) noexcept;

    bool get_open() const noexcept {
        return open;
    }
};