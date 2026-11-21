#pragma once

#include <gui/utils/utils.hpp>

class gb_debugger_t {
private:
    gb_t* gb = nullptr;

    bool request_open_breakpoint_popup = false;
    
    bool breakpoint_popup_open = false;
    
    bool breakpoint_popup_edit = false;
    
    ImVec2 breakpoint_popup_start_pos;
    ImVec2 breakpoint_popup_min_size;
    ImVec2 breakpoint_popup_max_size;
    
    size_t breakpoint_max_address;
    float breakpoint_max_address_text_width;
    char breakpoint_max_address_text[32];

    gb_breakpoint_t temp_breakpoint;

    std::list<gb_breakpoint_t*> breakpoints;

    gb_breakpoint_t* breakpoint_selected = nullptr;
    
    bool open = false;
    
    void add_breakpoint();
    void edit_breakpoint();
    void delete_breakpoint();

    void update_breakpoint_popup_size_constraints();
    void update_breakpoint_max_address();
    
    void open_breakpoint_popup(bool edit);

    void render_breakpoint_popup();
    void render_breakpoints();

    void render_registers();

    void render_flags();

    void render_others();
    
    void render_disassembly();
public:
    void init(gb_t* _gb);
    void uninit();

    void render();

    void clear();

    void set_open(bool _open) noexcept;

    bool get_open() const noexcept {
        return open;
    }
};