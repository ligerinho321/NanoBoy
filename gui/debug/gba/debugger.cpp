#include <gui/debug/gba/debugger.hpp>

void gba_debugger_t::init(gba_t* _gba){
    gba = _gba;

    update_breakpoint_popup_size_constraints();
}

void gba_debugger_t::uninit(){
    clear();
}


void gba_debugger_t::add_breakpoint(){
    gba_breakpoint_t* breakpoint = new gba_breakpoint_t(temp_breakpoint);

    gba_breakpoint_manager_add(gba,breakpoint);

    breakpoints.push_back(breakpoint);

    breakpoint_selected = breakpoint;
}

void gba_debugger_t::edit_breakpoint(){
    breakpoint_selected->enabled = temp_breakpoint.enabled;
    breakpoint_selected->memory_type = temp_breakpoint.memory_type;
    breakpoint_selected->flags = temp_breakpoint.flags;
    breakpoint_selected->address = temp_breakpoint.address;
}

void gba_debugger_t::delete_breakpoint(){
    gba_breakpoint_manager_remove(gba,breakpoint_selected);

    breakpoints.remove(breakpoint_selected);
    
    delete breakpoint_selected;

    breakpoint_selected = nullptr;
}


void gba_debugger_t::update_breakpoint_popup_size_constraints(){
    ImGuiStyle& style = ImGui::GetStyle();

    float title_bar_height = ImGui::GetFrameHeight();

    //MemoryTypeCombo + Flags + AddressScalarInput + (EnabledCheckbox + OkButton + CancelButton);
    float content_height = ImGui::GetFrameHeightWithSpacing() * 4.0f;

    float breakpoint_popup_height =  title_bar_height + content_height + style.WindowPadding.y * 2.0f;

    breakpoint_popup_min_size.x = style.WindowMinSize.x;
    breakpoint_popup_min_size.y = breakpoint_popup_height;

    breakpoint_popup_max_size.x = FLT_MAX;
    breakpoint_popup_max_size.y = breakpoint_popup_height;
}

void gba_debugger_t::update_breakpoint_max_address(){
    breakpoint_max_address = gba_memory_type_length(gba,temp_breakpoint.memory_type);

    if(breakpoint_max_address > 0){
        --breakpoint_max_address;
    }

    snprintf(breakpoint_max_address_text,sizeof(breakpoint_max_address_text),"(Max: $%zX)",breakpoint_max_address);

    breakpoint_max_address_text_width = ImGui::CalcTextSize(breakpoint_max_address_text).x;
}


void gba_debugger_t::open_breakpoint_popup(bool edit){
    breakpoint_popup_edit = edit;
    request_open_breakpoint_popup = true;

    if(edit){
        temp_breakpoint.enabled = breakpoint_selected->enabled;
        temp_breakpoint.memory_type = breakpoint_selected->memory_type;
        temp_breakpoint.flags = breakpoint_selected->flags;
        temp_breakpoint.address = breakpoint_selected->address;
    }
    else{    
        temp_breakpoint.enabled = false;
        temp_breakpoint.memory_type = gba_memory_cpu_type;
        temp_breakpoint.flags = gba_breakpoint_execution_flag;
        temp_breakpoint.address = 0;
    }
}


void gba_debugger_t::render_breakpoint_popup(){

    if(request_open_breakpoint_popup){
        request_open_breakpoint_popup = false;

        ImGui::OpenPopup(breakpoint_popup_edit ? "Edit Breakpoint" : "Add Breakpoint");
        
        breakpoint_popup_open = true;

        update_breakpoint_max_address();

        ImVec2 window_pos = ImGui::GetWindowPos();
        ImVec2 window_size = ImGui::GetWindowSize();

        breakpoint_popup_start_pos.x = window_pos.x + window_size.x * 0.5f;
        breakpoint_popup_start_pos.y = window_pos.y + window_size.y * 0.5f;
    }

    if(!breakpoint_popup_open) return;


    ImGui::SetNextWindowSizeConstraints(breakpoint_popup_min_size,breakpoint_popup_max_size);

    ImGui::SetNextWindowPos(breakpoint_popup_start_pos,ImGuiCond_Appearing,ImVec2(0.5f,0.5f));


    if(!ImGui::BeginPopupModal(breakpoint_popup_edit ? "Edit Breakpoint" : "Add Breakpoint",&breakpoint_popup_open)) return;


    ImGuiStyle& style = ImGui::GetStyle();


    ImGui::AlignTextToFramePadding();

    ImGui::TextUnformatted("Memory Type:");

    ImGui::SameLine(0.0f,style.ItemInnerSpacing.x);

    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

    if(ImGui::BeginCombo("##MemoryTypeCombo",gba_memory_type_names[temp_breakpoint.memory_type])){
        for(int i = 0; i < gba_memory_type_count; ++i){
            if(
                (i == gba_memory_rom_type && !gba->cartridge.rom_length) ||
                (i == gba_memory_sram_type && !gba->cartridge.sram_length)
            ){
                continue;
            }

            if(ImGui::Selectable(gba_memory_type_names[i],temp_breakpoint.memory_type == i) && temp_breakpoint.memory_type != i){
                temp_breakpoint.memory_type = i;
                
                update_breakpoint_max_address();

                if(temp_breakpoint.address > breakpoint_max_address){
                    temp_breakpoint.address = breakpoint_max_address;
                }
            }
        }
        ImGui::EndCombo();
    }

    ImGui::AlignTextToFramePadding();

    ImGui::TextUnformatted("Flags:");

    ImGui::SameLine(0.0f,style.ItemInnerSpacing.x);

    ImGui::CheckboxFlags("Execution",&temp_breakpoint.flags,gba_breakpoint_execution_flag);
    ImGui::SameLine();
    ImGui::CheckboxFlags("Write",&temp_breakpoint.flags,gba_breakpoint_write_flag);
    ImGui::SameLine();
    ImGui::CheckboxFlags("Read",&temp_breakpoint.flags,gba_breakpoint_read_flag);


    ImGui::AlignTextToFramePadding();
    
    ImGui::TextUnformatted("Address:");
    
    ImGui::SameLine(0.0f,style.ItemInnerSpacing.x);

    float input_scalar_width = ImGui::GetContentRegionAvail().x - breakpoint_max_address_text_width - style.ItemSpacing.x;

    ImGui::SetNextItemWidth(input_scalar_width);

    ImU64 temp_address = temp_breakpoint.address;

    if(ImGui::InputScalar("##AddressInputScalar",ImGuiDataType_U64,&temp_address,nullptr,nullptr,"%llX",ImGuiInputTextFlags_CharsHexadecimal)){
        if(temp_address > breakpoint_max_address){
            temp_address = breakpoint_max_address;
        }
        temp_breakpoint.address = temp_address;
    }
    
    ImGui::SameLine();

    ImGui::TextUnformatted(breakpoint_max_address_text);


    ImGui::Checkbox("Enabled",&temp_breakpoint.enabled);

    ImGui::SameLine();

    const char* ok = "Ok";
    const char* cancel = "Cancel";

    float ok_button_width = ImGui::CalcTextSize(ok).x + style.FramePadding.x * 2.0f;
    float cancel_button_width = ImGui::CalcTextSize(cancel).x + style.FramePadding.x * 2.0f;

    ImGui::SetCursorPosX((ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x) - (ok_button_width + cancel_button_width + style.ItemSpacing.x));

    ImGui::BeginDisabled(!temp_breakpoint.flags);

    if(ImGui::Button(ok)){
        if(breakpoint_popup_edit){
            edit_breakpoint();
        }
        else{
            add_breakpoint();
        }
        breakpoint_popup_open = false;
    }

    ImGui::EndDisabled();

    ImGui::SameLine();

    if(ImGui::Button(cancel)){
        breakpoint_popup_open = false;
    }

    ImGui::EndPopup();
}

void gba_debugger_t::render_breakpoints(){
    ImGui::SeparatorText("Breakpoints");

    if(ImGui::Button("Add")) open_breakpoint_popup(false);

    ImGui::SameLine();

    ImGui::BeginDisabled(breakpoint_selected == nullptr);

    if(ImGui::Button("Edit")) open_breakpoint_popup(true);

    ImGui::SameLine();

    if(ImGui::Button("Delete")) delete_breakpoint();

    ImGui::EndDisabled();

    if(ImGui::BeginTable("BreakpointTable",4,ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders,ImGui::GetContentRegionAvail())){
        
        ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed,ImGui::GetFrameHeight());
        ImGui::TableSetupColumn("Memory Type",ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Flags",ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Address",ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableHeadersRow();

        int id = 0;
        for(auto breakpoint : breakpoints){
            ImGui::PushID(id++);

            ImGui::TableNextRow();

            ImGui::TableNextColumn();

            ImGui::Checkbox("##CheckBox",&breakpoint->enabled);

            ImGui::TableNextColumn();

            if(ImGui::Selectable(gba_memory_type_names[breakpoint->memory_type],breakpoint_selected == breakpoint,ImGuiSelectableFlags_SpanAllColumns)){
                breakpoint_selected = breakpoint;
            }

            ImGui::TableNextColumn();

            bool execution = (breakpoint->flags & gba_breakpoint_execution_flag) != 0;
            bool write = (breakpoint->flags & gba_breakpoint_write_flag) != 0;
            bool read = (breakpoint->flags & gba_breakpoint_read_flag) != 0;

            ImGui::Text("%s%s%s",execution ? "E" : "-",write ? "W" : "-",read ? "R" : "-");

            ImGui::TableNextColumn();

            ImGui::Text("$%zX",breakpoint->address);

            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    render_breakpoint_popup();
}


const char* gba_debugger_t::get_cpu_mode_string(uint8_t mode){
    switch(mode){
        case gba_cpu_user_mode:       return "User";
        case gba_cpu_fiq_mode:        return "FIQ";
        case gba_cpu_irq_mode:        return "IRQ";
        case gba_cpu_supervisor_mode: return "Supervisor";
        case gba_cpu_abort_mode:      return "Abort";
        case gba_cpu_undefined_mode:  return "Undefined";
        case gba_cpu_system_mode:     return "System";
        default:                      return "Invalid";
    }
}

void gba_debugger_t::render_registers(){

    ImGui::SeparatorText("Registers");

    float input_width = ImGui::CalcTextSize("00000000").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    
    const char* input_format = "%08X";

    ImGuiInputTextFlags input_flags = ImGuiInputTextFlags_CharsHexadecimal;

    gba_cpu_t* cpu = &gba->cpu;

    ImGui::BeginDisabled(!gba->paused);

    if(ImGui::BeginTable("RegistersTable",2)){
        
        ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed);

        for(int i = 0; i < 16; ++i){
            
            if(!(i & 1)) ImGui::TableNextRow();

            ImGui::TableNextColumn();

            ImGui::SetNextItemWidth(input_width);

            ImGui::InputScalar(gba_r_str[i],ImGuiDataType_U32,cpu->r + i,nullptr,nullptr,input_format,input_flags);
        }

        ImGui::EndTable();
    }

    ImGui::SetNextItemWidth(input_width);
    ImGui::InputScalar("CPSR",ImGuiDataType_U32,&cpu->cpsr,nullptr,nullptr,input_format,ImGuiInputTextFlags_ReadOnly);
    
    ImGui::EndDisabled();
}

void gba_debugger_t::render_flags(){

    ImGui::SeparatorText("Flags");

    ImGui::BeginDisabled(!gba->paused);

    gba_cpu_t* cpu = &gba->cpu;

    ImGui::CheckboxFlags("N",&cpu->cpsr,gba_cpu_negative_flag);

    ImGui::SameLine();

    ImGui::CheckboxFlags("Z",&cpu->cpsr,gba_cpu_zero_flag);

    ImGui::SameLine();

    ImGui::CheckboxFlags("C",&cpu->cpsr,gba_cpu_carry_flag);

    ImGui::SameLine();

    ImGui::CheckboxFlags("V",&cpu->cpsr,gba_cpu_overflow_flag);

    ImGui::SameLine();

    ImGui::CheckboxFlags("IRQ",&cpu->cpsr,gba_cpu_irq_flag);

    ImGui::SameLine();

    ImGui::CheckboxFlags("FIQ",&cpu->cpsr,gba_cpu_fiq_flag);

    ImGui::SameLine();

    ImGui::CheckboxFlags("Thumb",&cpu->cpsr,gba_cpu_thumb_flag);

    ImGui::EndDisabled();

    ImGui::Text("Mode: %s",get_cpu_mode_string(cpu->cpsr & gba_cpu_mode_flag));
}

void gba_debugger_t::render_timing(){
    ImGui::SeparatorText("Timing");

    ImGui::Text("GBA Cycle: %" PRIu64,gba->cycle);
    ImGui::Text("PPU Scanline: %d",gba->ppu.scanline);
}

void gba_debugger_t::render_disassembly(){

    ImGui::SeparatorText("Disassembly");

    ImVec2 child_size(
        0.0f,
        ImGui::GetContentRegionAvail().y * 0.6f - ImGui::GetTextLineHeight() + ImGui::GetStyle().SeparatorTextPadding.y * 2.0f
    );

    if(ImGui::BeginChild("DisassemblyChild",child_size,ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){

        char buffer[256] = {};

        int op_length = (gba->cpu.cpsr & gba_cpu_thumb_flag) ? 2 : 4;
        uint32_t current_address = gba->cpu.pipeline.execute.address;
        uint32_t start_address = current_address - 10 * op_length;

        gba_disassembler_t disassembler = {
            .gba = gba,
            .pc = start_address,
            .show_byte_code = show_byte_code,
            .use_lower_case = use_lower_case,
            .dst = buffer,
            .len = 0,
            .cap = sizeof(buffer)
        };

        for(int i = 0; i < 21; ++i){
            
            if(disassembler.pc == current_address){
                
                ImVec2 cursor = ImGui::GetCursorScreenPos();
                
                float width = ImGui::GetContentRegionAvail().x;
                
                float height = ImGui::GetTextLineHeight();

                uint32_t color = ImGui::ColorConvertFloat4ToU32(ImGui::GetStyle().Colors[ImGuiCol_FrameBg]);

                ImGui::GetWindowDrawList()->AddRectFilled(cursor,ImVec2(cursor.x + width,cursor.y + height),color);
            }

            gba_disassembler_disassemble(&disassembler);

            ImGui::Text("%s",buffer);
        }
    }

    ImGui::EndChild();
}


void gba_debugger_t::render(){
    if(!open) return;

    if(!gba->cartridge_inserted){
        set_open(false);
        return;
    }

    bool _open = open;

    if(ImGui::Begin("Debugger",&_open)){

        ImGui::BeginDisabled(!gba->paused);

        if(ImGui::Button("Run")) gba_pause(gba,false);

        ImGui::EndDisabled();

        ImGui::SameLine();

        ImGui::BeginDisabled(gba->paused);

        if(ImGui::Button("Pause")) gba_pause(gba,true);

        ImGui::EndDisabled();

        ImGui::SameLine();

        if(ImGui::Button("Step")) gba_execute_step(gba);

        ImGui::SameLine();

        if(ImGui::Button("Step Scanline")) gba_execute_step_scanline(gba);

        ImGui::SameLine();

        if(ImGui::Button("Step Frame")) gba_execute_step_frame(gba);

        
        if(ImGui::BeginTable("DebuggerTable",2)){

            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthStretch);

            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed);

            ImGui::TableNextRow();

            ImGui::TableNextColumn();

            render_disassembly();

            render_breakpoints();

            ImGui::TableNextColumn();

            render_registers();

            render_flags();

            render_timing();

            ImGui::SeparatorText("Disassembly Settings");

            ImGui::Checkbox("Show Byte Code",&show_byte_code);

            ImGui::Checkbox("Use Lower Case",&use_lower_case);

            gba_prefetch_t* prefetch = &gba->prefetch;
            ImGui::Text("Head: %08X",prefetch->head);
            ImGui::Text("Tail: %08X",prefetch->tail);
            ImGui::Text("Length: %d",prefetch->length);
            ImGui::Text("Full: %d",prefetch->full);
            ImGui::Text("Clocked: %d",prefetch->clocked);
            ImGui::Text("Sequential: %d",prefetch->sequential);
            ImGui::Text("Countdown: %d",prefetch->countdown);
            ImGui::Text("N: %d S: %d",gba->memory.waitstate_control.ws0_first_access,gba->memory.waitstate_control.ws0_second_access);

            ImGui::EndTable();
        }
    }
    ImGui::End();

    set_open(_open);
}


void gba_debugger_t::clear(){
    gba_breakpoint_manager_clear(gba);

    for(auto breakpoint : breakpoints){
        delete breakpoint;
    }

    breakpoint_selected = nullptr;
    
    breakpoints.clear();
}


void gba_debugger_t::set_open(bool _open) noexcept {
    if(_open == open) return;

    open = _open;

    if(open){
        gba_breakpoint_manager_enable(gba,true);

        gba_pause(gba,true);
    }
    else{
        gba_breakpoint_manager_enable(gba,false);
    }
}