#include <gui/savestate/savestate.hpp>
#include <gui/nanoboy/nanoboy.hpp>

static const char* str_save = "Save";
static const char* str_load = "Load";
static const char* str_delete = "Delete";


void savestate_t::init(nanoboy_t* _nanoboy){

    nanoboy = _nanoboy;
    
    for(int i = 0; i < savestate_t::number_of_slots; ++i){
        slots[i].name = "Slot #" + std::to_string(i + 1);
    }

    ImGuiStyle& style = ImGui::GetStyle();

    float width = 0.0f;

    float save_width = ImGui::CalcTextSize(str_save).x;
    
    width = emu_max(width,save_width);
    
    float load_width = ImGui::CalcTextSize(str_load).x;
    
    width = emu_max(width,load_width);

    float delete_width = ImGui::CalcTextSize(str_delete).x;

    width = emu_max(width,delete_width);

    button_size.x = width + style.FramePadding.x * 2.0f;
    button_size.y = 0.0f;
}

void savestate_t::uninit(){
    for(slot_t& slot : slots){
        if(slot.screenshot != nullptr){
            SDL_DestroyTexture(slot.screenshot);
        }
    }
}


void savestate_t::update_console(){
    if(!nanoboy->console) return;

    int width = nanoboy->console->screen_width();
    int height = nanoboy->console->screen_height();

    for(slot_t& slot : slots){

        if(slot.screenshot != nullptr){
            SDL_DestroyTexture(slot.screenshot);
        }

        slot.screenshot = SDL_CreateTexture(nanoboy->renderer,SDL_PIXELFORMAT_RGB24,SDL_TEXTUREACCESS_STREAMING,width,height);
    }
}


void savestate_t::load(std::filesystem::path path,std::string rom_name){
    
    for(int i = 0; i < savestate_t::number_of_slots; ++i){
        slots[i].path = path / (rom_name + "_" + std::to_string(i + 1) + ".ss");
    }

    update_slots();
}

void savestate_t::unload(){
    for(auto& slot : slots){
        slot.path.clear();
        slot.exists = false;
        slot.last_write_time = (time_t)-1;
        slot.timestamp = 0;
        clear_texture(slot.screenshot,nanoboy->console->screen_height());
    }
}


void savestate_t::save_slot(int index){    
    if(nanoboy->console->savestate_serialize(slots[index].path.u8string().c_str())){

        nanoboy->notification_manager.push_notification("State #%d Saved",index);
    }
    else{
        nanoboy->notification_manager.push_notification("Failed To Save State #%d",index);
    }
    
    update_slots();
}

void savestate_t::load_slot(int index){
    SDL_LockAudioDevice(nanoboy->audio_device);

    if(nanoboy->console->savestate_deserialize(slots[index].path.u8string().c_str())){

        nanoboy->notification_manager.push_notification("State #%d Loaded",index);
    }
    else{
        nanoboy->notification_manager.push_notification("Failed To Load State #%d",index);
    }

    SDL_UnlockAudioDevice(nanoboy->audio_device);
}

void savestate_t::delete_slot(int index){
    try{
        std::filesystem::remove(slots[index].path);

        nanoboy->notification_manager.push_notification("State #%d Deleted",index);

        update_slots();
    }
    catch(std::exception& exception){

        nanoboy->notification_manager.push_notification("Failed To Delete State #%d",index);

        emu_printf_error(exception.what());
    }
}


void savestate_t::update_slots(){

    for(auto& slot : slots){

        bool exists = std::filesystem::exists(slot.path);

        if(slot.exists && !exists){
            slot.last_write_time = (size_t)-1;
            slot.timestamp = 0;
            clear_texture(slot.screenshot,nanoboy->console->screen_height());
        }

        slot.exists = exists;

        if(!slot.exists) continue;

        time_t last_write_time = get_file_last_write_time(slot.path);

        if(slot.last_write_time == last_write_time) continue;

        slot.last_write_time = last_write_time;


        console_savestate_info_t info{};

        if(!nanoboy->console->savestate_get_info(slot.path.u8string().c_str(),&info)) continue;

        slot.timestamp = info.timestamp;

        uint8_t* pixels = nullptr;
        int pitch = 0;
        
        if(SDL_LockTexture(slot.screenshot,nullptr,(void**)&pixels,&pitch) < 0){
            printf("SDL_LockTexture: %s\n",SDL_GetError());
            continue;
        }

        memcpy(pixels,info.screenshot,nanoboy->console->screen_length());

        SDL_UnlockTexture(slot.screenshot);
    }

    last_update_time = std::chrono::steady_clock::now();

}


void savestate_t::shortcut_event(){

    if(!nanoboy->console || !nanoboy->console->cartridge_inserted()) return;

    std::chrono::nanoseconds elapsed = std::chrono::steady_clock::now() - last_update_time;

    if(std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() >= 1){
        update_slots();
    }

    shortcut_settings_t& shortcut = nanoboy->shortcut_settings;

    for(int i = 0; i < savestate_t::number_of_slots; ++i){
        if(shortcut.down(shortcut_settings_t::savestate_slot1 + i)){
            save_slot(i);
        }
        if(shortcut.down(shortcut_settings_t::loadstate_slot1 + i)){
            if(slots[i].exists){
                load_slot(i);
            }
        }
    }
}


void savestate_t::render_menu_bar(){

    shortcut_settings_t& shortcut = nanoboy->shortcut_settings;
    bool cartridge_inserted = nanoboy->console != nullptr && nanoboy->console->cartridge_inserted();

    if(ImGui::BeginMenu("Save State",cartridge_inserted)){

        for(int i = 0; i < savestate_t::number_of_slots; ++i){

            ImGui::PushID(i);

            std::string label = std::to_string(i + 1) + ". " + (slots[i].exists ? get_time_formated(slots[i].last_write_time) : "Empty");
            
            if(ImGui::MenuItem(label.c_str(),shortcut.str_keyboard(shortcut_settings_t::savestate_slot1 + i))){
                save_slot(i);
            }

            ImGui::PopID();
        }

        ImGui::EndMenu();
    }

    if(ImGui::BeginMenu("Load State",cartridge_inserted)){

        for(int i = 0; i < savestate_t::number_of_slots; ++i){

            ImGui::PushID(i);

            std::string label = std::to_string(i + 1) + ". " + (slots[i].exists ?  get_time_formated(slots[i].last_write_time) : "Empty");
            
            if(ImGui::MenuItem(label.c_str(),shortcut.str_keyboard(shortcut_settings_t::loadstate_slot1 + i),nullptr,slots[i].exists)){
                load_slot(i);
            }

            ImGui::PopID();
        }

        ImGui::EndMenu();
    }

    if(ImGui::MenuItem("Save State Menu",shortcut.str_keyboard(shortcut_settings_t::savestate_menu),nullptr,cartridge_inserted)){
        open = true;
    }
}

void savestate_t::render(){

    if(!open) return;

    if(!nanoboy->console || !nanoboy->console->cartridge_inserted()){
        open = false;
        return;
    }

    if(ImGui::Begin("Save State Menu",&open)){

        if(ImGui::BeginTable("SlotsTable",3,ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersInnerH)){

            ImGui::TableSetupColumn("Screenshot",ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("Information",ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Control",ImGuiTableColumnFlags_WidthFixed);

            for(int i = 0; i < savestate_t::number_of_slots; ++i){

                ImGui::TableNextRow();

                ImGui::TableNextColumn();
                
                ImGui::Image((ImTextureRef)slots[i].screenshot,screenshot_size);
                
                ImGui::TableNextColumn();

                ImGui::TextUnformatted(slots[i].name.c_str());

                if(slots[i].exists){
                    ImGui::TextUnformatted(get_time_formated(slots[i].last_write_time));
                }
                else{
                    ImGui::TextUnformatted("Empty");
                }

                ImGui::TableNextColumn();

                ImGui::PushID(i);

                if(ImGui::Button(str_save,button_size)){
                    save_slot(i);
                }

                ImGui::BeginDisabled(!slots[i].exists);

                if(ImGui::Button(str_load,button_size)){
                    load_slot(i);
                }
                
                if(ImGui::Button(str_delete,button_size)){
                    delete_slot(i);
                }

                ImGui::EndDisabled();

                ImGui::PopID();
            }

            ImGui::EndTable();
        }

    }
    ImGui::End();
}