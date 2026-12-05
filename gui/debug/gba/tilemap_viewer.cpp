#include <gui/debug/gba/tilemap_viewer.hpp>

void gba_tilemap_viewer_t::init(gba_t* _gba,SDL_Renderer* renderer){
    gba = _gba;

    file_save.init();
    file_save.set_extensions(image_extensions,image_extensions_count);
    file_save.set_callback(file_save_callback,this);

    for(int i = 0; i < background_count; ++i){
        backgrounds[i] = SDL_CreateTexture(renderer,texture_format,texture_access,texture_width,texture_height);
    }

    bg_palette.init(renderer);

    input_scalar_width = get_input_scalar_width(8);
}

void gba_tilemap_viewer_t::uninit(){
    gba_ppu_remove_handler(gba,&ppu_handler);

    for(int i = 0; i < background_count; ++i){
        SDL_DestroyTexture(backgrounds[i]);
    }

    bg_palette.uninit();
}


void gba_tilemap_viewer_t::file_save_callback(void* userdata,std::filesystem::path path){
    gba_tilemap_viewer_t* tilemap_viewer = (gba_tilemap_viewer_t*)userdata;
}

void gba_tilemap_viewer_t::ppu_callback(void* userdata){
    gba_tilemap_viewer_t* tilemap_viewer = (gba_tilemap_viewer_t*)userdata;
    gba_ppu_t* ppu = &tilemap_viewer->gba->ppu;

    tilemap_viewer->bg_mode = ppu->lcd_control.bg_mode;
    tilemap_viewer->frame_select = ppu->lcd_control.frame_select;
    memcpy(tilemap_viewer->bg_control,ppu->bg_control,sizeof(tilemap_viewer->bg_control));
    memcpy(tilemap_viewer->bg_scroll,ppu->bg_scroll,sizeof(tilemap_viewer->bg_scroll));
    
    tilemap_viewer->bg_palette.update_data(ppu->cram);

    memcpy(tilemap_viewer->vram,ppu->vram,sizeof(tilemap_viewer->vram));

    switch(tilemap_viewer->bg_mode){
        case 0x00:
            tilemap_viewer->update_tilemap(0);
            tilemap_viewer->update_tilemap(1);
            tilemap_viewer->update_tilemap(2);
            tilemap_viewer->update_tilemap(3);
            break;
        case 0x01:
            tilemap_viewer->update_tilemap(0);
            tilemap_viewer->update_tilemap(1);
            tilemap_viewer->update_affine_tilemap(2);
            break;
        case 0x02:
            tilemap_viewer->update_affine_tilemap(2);
            tilemap_viewer->update_affine_tilemap(3);
            break;
        case 0x03:
            tilemap_viewer->update_bitmap_mode3();
            break;
        case 0x04:
            tilemap_viewer->update_bitmap_mode4();
            break;
        case 0x05:
            tilemap_viewer->update_bitmap_mode5();
            break;
    }
}


void gba_tilemap_viewer_t::update_tilemap(uint8_t index){

    int horizontal_maps = (bg_control[index].map_size & 0x01) ? 2 : 1;
    int vertical_maps = (bg_control[index].map_size & 0x02) ? 2 : 1;

    uint32_t map_base_address = bg_control[index].map_base_block * 0x0800;
    uint32_t tile_base_address = bg_control[index].tile_base_block * 0x4000;

    bool bpp8 = bg_control[index].color_depth;

    SDL_Rect rect{
        .x = 0,
        .y = 0,
        .w = horizontal_maps * 256,
        .h = vertical_maps * 256
    };

    uint8_t* pixels = nullptr;
    int pitch = 0;

    SDL_LockTexture(backgrounds[index],&rect,(void**)&pixels,&pitch);

    for(int y = 0; y < vertical_maps; ++y){
        for(int x = 0; x < horizontal_maps; ++x){

            uint8_t* base_pixels = pixels + (y * 256 * pitch) + (x * 256 * 4);

            if(bpp8){
                update_piece_tilemap<true>(base_pixels,pitch,map_base_address,tile_base_address);
            }
            else{
                update_piece_tilemap<false>(base_pixels,pitch,map_base_address,tile_base_address);
            }

            map_base_address += 0x0800;
        }
    }

    SDL_UnlockTexture(backgrounds[index]);

    bg_size[index] = ImVec2(rect.w,rect.h);
    bg_uv1[index] = ImVec2((float)rect.w / (float)texture_width,(float)rect.h / (float)texture_height);
}

template <bool bpp8>
void gba_tilemap_viewer_t::update_piece_tilemap(uint8_t* pixels,int pitch,uint32_t map_base_address,uint32_t tile_base_address){

    for(int row = 0; row < 32; ++row){
        for(int col = 0; col < 32; ++col){

            uint32_t entry_address = map_base_address + (row * 64) + (col * 2);
            
            //assert(entry_address < 0x10000);

            uint16_t entry = *(uint16_t*)(vram + entry_address);
            
            uint16_t tile_index = entry & 0x03FF;
            bool horizontal_flip = (entry & 0x0400) != 0x00;
            bool vertical_flip = (entry & 0x0800) != 0x00;

            //assert(tile_address < 0x10000);

            if constexpr (bpp8){

                uint32_t tile_address = tile_base_address + (tile_index << 6);

                for(int y = 0; y < 8; ++y){
                    
                    uint8_t y_offset = (vertical_flip ? 7 - y : y) * 8;

                    for(int x = 0; x < 8; ++x){

                        uint8_t x_offset = horizontal_flip ? 7 - x : x;

                        uint8_t color_index = vram[tile_address + y_offset + x_offset];

                        SDL_Color color = bg_palette.colors32[color_index];

                        uint8_t* pixel = pixels + (row * 8 + y) * pitch + (col * 8 + x) * 4;

                        pixel[0] = color.r;
                        pixel[1] = color.g;
                        pixel[2] = color.b;
                        pixel[3] = color.a;
                    }
                }
            }
            else{
                uint16_t tile_address = tile_base_address + (tile_index << 5);
                
                uint8_t palette_index = (entry >> 0x0C) & 0x0F;

                SDL_Color* palette = bg_palette.colors32 + palette_index * 16;

                for(int y = 0; y < 8; ++y){

                    uint8_t y_offset = (vertical_flip ? 7 - y : y) * 4;

                    for(int x = 0; x < 8; ++x){

                        uint8_t x_offset = horizontal_flip ? 7 - x : x;

                        uint8_t color_index = vram[tile_address + y_offset + (x_offset >> 0x01)];

                        SDL_Color color;

                        if(color_index){
                            color = palette[(color_index >> ((x_offset & 0x01) ? 0x04 : 0x00)) & 0x0F];
                        }
                        else{
                            color = bg_palette.colors32[0];
                        }

                        uint8_t* pixel = pixels + (row * 8 + y) * pitch + (col * 8 + x) * 4;

                        pixel[0] = color.r;
                        pixel[1] = color.g;
                        pixel[2] = color.b;
                        pixel[3] = color.a;
                    }
                }
            }
        }
    }
}


void gba_tilemap_viewer_t::update_affine_tilemap(uint8_t index){
    
    int size = 128 << bg_control[index].map_size;
    int tiles = size >> 3;

    uint32_t map_base_address = bg_control[index].map_base_block * 0x0800;
    uint32_t tile_base_address = bg_control[index].tile_base_block * 0x4000;

    SDL_Rect rect{
        .x = 0,
        .y = 0,
        .w = size,
        .h = size
    };

    uint8_t* pixels = nullptr;
    int pitch = 0;

    SDL_LockTexture(backgrounds[index],&rect,(void**)&pixels,&pitch);

    for(int row = 0; row < tiles; ++row){
        for(int col = 0; col < tiles; ++col){

            uint32_t entry_address = map_base_address + (row * tiles) + col;

            //assert(entry_address < 0x10000);

            uint8_t tile_index = vram[entry_address];

            uint32_t tile_address = tile_base_address + tile_index * 64;

            //assert(tile_address < 0x10000);

            for(int y = 0; y < 8; ++y){
                for(int x = 0; x < 8; ++x){
                    uint8_t color_index = vram[tile_address + (y * 8) + x];

                    SDL_Color color = bg_palette.colors32[color_index];

                    uint8_t* pixel = pixels + (row * 8 + y) * pitch + (col * 8 + x) * 4;

                    pixel[0] = color.r;
                    pixel[1] = color.g;
                    pixel[2] = color.b;
                    pixel[3] = color.a;
                }
            }
        }
    }

    SDL_UnlockTexture(backgrounds[index]);

    bg_size[index] = ImVec2(rect.w,rect.h);
    bg_uv1[index] = ImVec2((float)rect.w / (float)texture_width,(float)rect.h / (float)texture_height);
}


void gba_tilemap_viewer_t::update_bitmap_mode3(){
    // 240x160 1 frame 15bpp

    SDL_Rect rect{
        .x = 0,
        .y = 0,
        .w = 240,
        .h = 160
    };

    uint8_t* pixels = nullptr;
    int pitch = 0;

    SDL_LockTexture(backgrounds[2],&rect,(void**)&pixels,&pitch);

    uint16_t* ptr = (uint16_t*)vram;

    for(int y = 0; y < rect.h; ++y){
        for(int x = 0; x < rect.w; ++x){

            SDL_Color color = rgb15_to_rgba32(*ptr++);

            uint8_t* pixel = pixels + (y * pitch) + (x * 4);

            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }

    SDL_UnlockTexture(backgrounds[2]);

    bg_size[2] = ImVec2(rect.w,rect.h);
    bg_uv1[2] = ImVec2((float)rect.w / (float)texture_width,(float)rect.h / (float)texture_height);
}

void gba_tilemap_viewer_t::update_bitmap_mode4(){
    // 240x160 2 frames 8bpp

    SDL_Rect rect{
        .x = 0,
        .y = 0,
        .w = 240,
        .h = 160
    };

    uint8_t* pixels = nullptr;
    int pitch = 0;

    SDL_LockTexture(backgrounds[2],&rect,(void**)&pixels,&pitch);

    uint8_t* ptr = vram + (frame_select ? 0xA000 : 0x0000);

    for(int y = 0; y < rect.h; ++y){
        for(int x = 0; x < rect.w; ++x){

            SDL_Color color = bg_palette.colors32[*ptr++];

            uint8_t* pixel = pixels + (y * pitch) + (x * 4);

            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }

    SDL_UnlockTexture(backgrounds[2]);

    bg_size[2] = ImVec2(rect.w,rect.h);
    bg_uv1[2] = ImVec2((float)rect.w / (float)texture_width,(float)rect.h / (float)texture_height);
}

void gba_tilemap_viewer_t::update_bitmap_mode5(){
    // 160x128 2 frames 15bpp

    SDL_Rect rect{
        .x = 0,
        .y = 0,
        .w = 160,
        .h = 128
    };

    uint8_t* pixels = nullptr;
    int pitch = 0;

    SDL_LockTexture(backgrounds[2],&rect,(void**)&pixels,&pitch);

    uint16_t* ptr = (uint16_t*)(vram + (frame_select ? 0xA000 : 0x0000));

    for(int y = 0; y < 128; ++y){
        for(int x = 0; x < 160; ++x){

            SDL_Color color = rgb15_to_rgba32(*ptr++);

            uint8_t* pixel = pixels + (y * pitch) + (x * 4);

            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }

    SDL_UnlockTexture(backgrounds[2]);

    bg_size[2] = ImVec2(160,128);
    bg_uv1[2] = ImVec2((float)160 / (float)texture_width,(float)128 / (float)texture_height);
}


void gba_tilemap_viewer_t::event(){
    if(!ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows)) return;

    if(ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Equal)){
        ++scale;
    }
    else if(ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Minus) && scale > image_min_scale){
        --scale;
    }
    else{
        ImGuiIO& io = ImGui::GetIO();
        if(io.KeyCtrl){
            if(io.MouseWheel > 0.0f && scale < image_max_scale){
                ++scale;
            }
            else if(io.MouseWheel < 0.0f && scale > image_min_scale){
                --scale;
            }
        }
    }
}

void gba_tilemap_viewer_t::render(){
    if(!open) return;

    if(!gba->cartridge_inserted){
        set_open(false);
        return;
    }

    bool _open = open;

    if(ImGui::Begin("Tilemap Viewer",&_open)){
        if(ImGui::BeginTable("TilemapViewerTable",2)){

            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed);

            ImGui::TableNextRow();

            ImGui::TableNextColumn();

            if(ImGui::BeginTabBar("TilemapViewerTabBar")){

                if(ImGui::BeginTabItem("BG0")){
                    
                    if(bg_mode < 2){
                        if(ImGui::BeginChild("BG0Child",ImVec2(0.0f,0.0f),ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){

                            ImVec2 size = bg_size[0];
                            size.x *= scale;
                            size.y *= scale;

                            ImGui::Image((ImTextureRef)backgrounds[0],size,ImVec2(0.0f,0.0f),bg_uv1[0]);
                        }
                        ImGui::EndChild();
                    }

                    ImGui::EndTabItem();
                }

                if(ImGui::BeginTabItem("BG1")){
                    
                    if(bg_mode < 2){
                        if(ImGui::BeginChild("BG1Child",ImVec2(0.0f,0.0f),ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){
                            
                            ImVec2 size = bg_size[1];
                            size.x *= scale;
                            size.y *= scale;

                            ImGui::Image((ImTextureRef)backgrounds[1],size,ImVec2(0.0f,0.0f),bg_uv1[1]);
                        }
                        ImGui::EndChild();
                    }

                    ImGui::EndTabItem();
                }
                if(ImGui::BeginTabItem("BG2")){
                    
                    if(ImGui::BeginChild("BG2Child",ImVec2(0.0f,0.0f),ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){
                        
                        ImVec2 size = bg_size[2];
                        size.x *= scale;
                        size.y *= scale;

                        ImGui::Image((ImTextureRef)backgrounds[2],size,ImVec2(0.0f,0.0f),bg_uv1[2]);
                    
                    }
                    ImGui::EndChild();

                    ImGui::EndTabItem();
                }
                if(ImGui::BeginTabItem("BG3")){
                    
                    if(bg_mode == 0 || bg_mode == 2){
                        if(ImGui::BeginChild("BG3Child",ImVec2(0.0f,0.0f),ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){
                            
                            ImVec2 size = bg_size[3];
                            size.x *= scale;
                            size.y *= scale;

                            ImGui::Image((ImTextureRef)backgrounds[3],size,ImVec2(0.0f,0.0f),bg_uv1[3]);
                        }
                        ImGui::EndChild();
                    }

                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }

            ImGui::TableNextColumn();

            if(ImGui::Button("Export")){
                file_save.set_open(true);
            }

            ImGui::SeparatorText("View Options");

            uint8_t v_step = 1;

            ImGui::SetNextItemWidth(input_scalar_width);
            if(ImGui::InputScalar("Refresh On Scanline",ImGuiDataType_U8,&ppu_handler.scanline,&v_step)){
                if(ppu_handler.scanline >= gba_scanlines){
                    ppu_handler.scanline = gba_scanlines - 1;
                }
            }

            uint16_t h_step = 1;

            ImGui::SetNextItemWidth(input_scalar_width);
            if(ImGui::InputScalar("Refresh On Cycle",ImGuiDataType_U16,&ppu_handler.cycle,&h_step)){
                if(ppu_handler.cycle >= gba_scanline_cycles){
                    ppu_handler.cycle = gba_scanline_cycles - 1;
                }
            }

            ImGui::Checkbox("Show Tile Grid",&show_tile_grid);

            ImGui::Checkbox("Show Scroll Overlay",&show_scroll_overlay);

            ImGui::EndTable();
        }

        event();

        file_save.render();
    }

    ImGui::End();

    set_open(_open);
}


void gba_tilemap_viewer_t::clear(){
    for(int i = 0; i < background_count; ++i){
        clear_texture(backgrounds[i],texture_height);
    }
}


void gba_tilemap_viewer_t::set_open(bool _open) noexcept {
    if(open == _open) return;

    open = _open;

    if(open){
        gba_ppu_add_handler(gba,&ppu_handler);
    }
    else{
        gba_ppu_remove_handler(gba,&ppu_handler);
    }
}