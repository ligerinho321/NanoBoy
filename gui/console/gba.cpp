#include <gui/console/gba.hpp>
#include <gui/nanoboy/nanoboy.hpp>

gba_console_t::gba_console_t(nanoboy_t* _nanoboy):console_t(_nanoboy){
    gba = gba_new();
    gba_keypad_set_callback(gba,keypad_callback,nanoboy);

    debugger.init(gba);
    memory_viewer.init(gba);
    tilemap_viewer.init(gba,nanoboy->renderer);
    palette_viewer.init(gba,nanoboy->renderer);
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

    for(int i = 0; i < gba_button_count; ++i){
        status[i] = input_settings.pressed(i);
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
    uint8_t* dst = nullptr;
    int pitch = 0;
    SDL_LockTexture(screen_texture,nullptr,(void**)&dst,&pitch);

    uint16_t* src = gba->ppu.screen;

    for(int i = 0; i < gba_screen_length; ++i){

        SDL_Color color = rgb15_to_rgba32(*src++);

        *dst++ = color.r;
        *dst++ = color.g;
        *dst++ = color.b;
        *dst++ = color.a;
    }


    SDL_UnlockTexture(screen_texture);
}


bool gba_console_t::take_screenshot(const char* path){
    gba_unused(path);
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

    gba_remove_cartridge(gba);
}


void gba_console_t::increase_speed(){

}

void gba_console_t::decrease_speed(){

}

void gba_console_t::set_speed(float speed){
    gba_unused(speed);
}

float gba_console_t::get_speed(){
    return 0.0f;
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

    gba_reset(gba);
}


void gba_console_t::save_ram(const char* path){
    gba_unused(path);
}

void gba_console_t::load_ram(const char* path){
    gba_unused(path);
}


void gba_console_t::save_rtc(const char* path){
    gba_unused(path);
}

void gba_console_t::load_rtc(const char* path){
    gba_unused(path);
}


void gba_console_t::save_cheats(const char* path){
    gba_unused(path);
}

void gba_console_t::load_cheats(const char* path){
    gba_unused(path);
}


bool gba_console_t::savestate_serialize(const char* path){
    gba_unused(path);
    return false;
}

bool gba_console_t::savestate_deserialize(const char* path){
    gba_unused(path);
    return false;
}

bool gba_console_t::savestate_get_info(const char* path,console_savestate_info_t* info){
    gba_unused(path);
    gba_unused(info);
    return false;
}


void gba_console_t::set_rewind_enabled(bool enabled){
    gba_unused(enabled);
}

void gba_console_t::set_rewind_capacity(uint32_t capacity){
    gba_unused(capacity);
}

void gba_console_t::set_rewind_recording_interval(uint32_t interval){
    gba_unused(interval);
}

void gba_console_t::set_rewind_frame_time(float time){
    gba_unused(time);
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
}