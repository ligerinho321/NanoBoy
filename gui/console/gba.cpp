#include <gui/console/gba.hpp>
#include <gui/nanoboy/nanoboy.hpp>

gba_console_t::gba_console_t(nanoboy_t* _nanoboy):console_t(_nanoboy){
    gba = gba_new();
    gba_keypad_set_callback(gba,keypad_callback,nanoboy);

    debugger.init(gba);
    memory_viewer.init(gba);
    tilemap_viewer.init(gba,nanoboy->renderer);
    palette_viewer.init(gba,nanoboy->renderer);
    wave_form.init(gba);

    init_rgba_lut();
}

gba_console_t::~gba_console_t(){

    debugger.uninit();
    tilemap_viewer.uninit();
    palette_viewer.uninit();

    gba_delete(gba);
}


void gba_console_t::keypad_callback(void* data,uint8_t* status){
    nanoboy_t* nanoboy = (nanoboy_t*)data;

    input_settings_t& input_settings = nanoboy->input_settings;

    status[gba_button_a] = input_settings.pressed(gba_button_a);
    status[gba_button_b] = input_settings.pressed(gba_button_b);

    status[gba_button_select] = input_settings.pressed(gba_button_select);
    status[gba_button_start] = input_settings.pressed(gba_button_start);

    if(input_settings.pressed(gba_button_right)){
        status[gba_button_right] = true;
    }
    else if(input_settings.pressed(gba_button_left)){
        status[gba_button_left] = true;
    }

    if(input_settings.pressed(gba_button_up)){
        status[gba_button_up] = true;
    }
    else if(input_settings.pressed(gba_button_down)){
        status[gba_button_down] = true;
    }

    status[gba_button_r] = input_settings.pressed(gba_button_r);
    status[gba_button_l] = input_settings.pressed(gba_button_l);
}


void gba_console_t::init_rgba_lut(){
    for(int i = 0; i < 32768; ++i){
        uint8_t r5 = (i >> 0x00) & 0x1F;
        uint8_t g5 = (i >> 0x05) & 0x1F;
        uint8_t b5 = (i >> 0x0A) & 0x1F;

        uint8_t r8 = (uint8_t)((r5 << 0x03) | (r5 >> 0x02));
        uint8_t g8 = (uint8_t)((g5 << 0x03) | (g5 >> 0x02));
        uint8_t b8 = (uint8_t)((b5 << 0x03) | (b5 >> 0x02));

        rgba_lut[i] = (r8 << 0x00) | (g8 << 0x08) | (b8 << 0x10) | 0xFF000000;
    }
}


void gba_console_t::create_screen_texture(){
    if(screen_texture != nullptr){
        SDL_DestroyTexture(screen_texture);
    }

    screen_texture = SDL_CreateTexture(
        nanoboy->renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        screen_width(),
        screen_height()
    );

    clear_texture(screen_texture,screen_height());
}

void gba_console_t::update_screen_texture(){
    uint32_t* dst = nullptr;
    int pitch = 0;
    SDL_LockTexture(screen_texture,nullptr,(void**)&dst,&pitch);

    uint16_t* src = gba->ppu.screen;

    for(int i = 0; i < gba_screen_length; ++i){
        *dst++ = rgba_lut[*src++];
    }


    SDL_UnlockTexture(screen_texture);
}


bool gba_console_t::take_screenshot(const char* path){
    emu_unused(path);
    return false;
}


bool gba_console_t::insert_cartridge(const char* path){
    return gba_insert_cartridge(gba,path);
}

bool gba_console_t::insert_cartridge_from_memory(uint8_t* rom,size_t length){
    return gba_insert_cartridge_from_memory(gba,rom,length);
}

void gba_console_t::remove_cartridge(){

    debugger.clear();
    memory_viewer.clear();
    palette_viewer.clear();
    wave_form.clear();

    clear_texture(screen_texture,screen_height());
    
    gba_remove_cartridge(gba);
}


void gba_console_t::increase_speed(){
    gba_set_speed(gba,gba->speed + gba_speed_step);
}

void gba_console_t::decrease_speed(){
    gba_set_speed(gba,gba->speed - gba_speed_step);
}

void gba_console_t::set_speed(float speed){
    gba_set_speed(gba,speed);
}

float gba_console_t::get_speed(){
    return gba->speed;
}

void gba_console_t::pause(){
    gba_pause(gba,!gba->paused);
}

bool gba_console_t::paused(){
    return gba->paused;
}

void gba_console_t::reset(){

    tilemap_viewer.clear();
    palette_viewer.clear();
    wave_form.clear();

    gba_reset(gba);
}


void gba_console_t::save_ram(const char* path){
    gba_cartridge_save_ram(gba,path);
}

void gba_console_t::load_ram(const char* path){
    gba_cartridge_load_ram(gba,path);
}


void gba_console_t::save_rtc(const char* path){
    emu_unused(path);
}

void gba_console_t::load_rtc(const char* path){
    emu_unused(path);
}


void gba_console_t::save_cheats(const char* path){
    emu_unused(path);
}

void gba_console_t::load_cheats(const char* path){
    emu_unused(path);
}


bool gba_console_t::savestate_serialize(const char* path){
    emu_unused(path);
    return false;
}

bool gba_console_t::savestate_deserialize(const char* path){
    emu_unused(path);
    return false;
}

bool gba_console_t::savestate_get_info(const char* path,console_savestate_info_t* info){
    emu_unused(path);
    emu_unused(info);
    return false;
}


void gba_console_t::set_rewind_enabled(bool enabled){
    emu_unused(enabled);
}

void gba_console_t::set_rewind_capacity(uint32_t capacity){
    emu_unused(capacity);
}

void gba_console_t::set_rewind_recording_interval(uint32_t interval){
    emu_unused(interval);
}

void gba_console_t::set_rewind_frame_time(float time){
    emu_unused(time);
}

bool gba_console_t::start_rewind(){
    return false;
}

bool gba_console_t::end_rewind(){
    return false;
}


void gba_console_t::execute_frame(){
    gba_execute_frame(gba);
}

void gba_console_t::render_imgui_windows(){
    debugger.render();
    memory_viewer.render();
    tilemap_viewer.render();
    palette_viewer.render();
    wave_form.render();
}