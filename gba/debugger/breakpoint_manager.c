#include "breakpoint_manager.h"
#include "../arm.h"
#include "../thumb.h"
#include "../gba.h"

void gba_breakpoint_manager_init(gba_breakpoint_manager_t* breakpoint_manager,gba_t* gba){
    breakpoint_manager->gba = gba;
}


bool gba_breakpoint_manager_check(gba_breakpoint_manager_t* breakpoint_manager){

    gba_cpu_t* cpu = &breakpoint_manager->gba->cpu;

    uint32_t address = cpu->r[15] - ((cpu->cpsr & gba_cpu_thumb_flag) ? 4 : 8);

    if(breakpoint_manager->last_check_address == address) return false;

    breakpoint_manager->last_check_address = address;

    if(!breakpoint_manager->breakpoints) return false;

    uint32_t opcode = cpu->pipeline.decode;

    gba_predict_access_t accesses[16] = {0};

    int len = 0;

    if(cpu->cpsr & gba_cpu_thumb_flag){

        uint32_t i = (opcode & 0x0000FF80) >> 7;

        switch(gba_thumb_category[i]){
            case gba_thumb_pc_relative_load:
                len = gba_predict_thumb_pc_relative_load(cpu,opcode,accesses);
                break;
            case gba_thumb_load_store_with_register_offset:
                len = gba_predict_thumb_load_store_with_register_offset(cpu,opcode,accesses);
                break;
            case gba_thumb_load_store_sign_extended_byte_halfword:
                len = gba_predict_thumb_load_store_sign_extended_byte_halfword(cpu,opcode,accesses);
                break;
            case gba_thumb_load_store_with_immediate_offset:
                len = gba_predict_thumb_load_store_with_immediate_offset(cpu,opcode,accesses);
                break;
            case gba_thumb_load_store_halfword:
                len = gba_predict_thumb_load_store_halfword(cpu,opcode,accesses);
                break;
            case gba_thumb_sp_relative_load_store:
                len = gba_predict_thumb_sp_relative_load_store(cpu,opcode,accesses);
                break;
            case gba_thumb_push_pop_registers:
                len = gba_predict_thumb_push_pop_registers(cpu,opcode,accesses);
                break;
            case gba_thumb_multiple_load_store:
                len = gba_predict_thumb_multiple_load_store(cpu,opcode,accesses);
                break;
        }
    }
    else if(gba_cpu_condition_table[((opcode >> 24) & 0xF0) | (cpu->cpsr >> 28)]){

        uint32_t i = ((opcode & 0x0FF00000) >> 16) | ((opcode & 0x000000F0) >> 4);

        switch(gba_arm_category[i]){
            case gba_arm_single_data_swap:
                len = gba_predict_arm_single_data_swap(cpu,opcode,accesses);
                break;
            case gba_arm_single_data_transfer:
                len = gba_predict_arm_single_data_transfer(cpu,opcode,accesses);
                break;
            case gba_arm_block_data_transfer:
                len = gba_predict_arm_block_data_transfer(cpu,opcode,accesses);
                break;
            case gba_arm_halfword_data_transfer:
                len = gba_predict_arm_halfword_data_transfer(cpu,opcode,accesses);
                break;
        }
    }


    gba_breakpoint_t* breakpoint = breakpoint_manager->breakpoints;

    while(breakpoint != NULL){

        if(!breakpoint->enabled || !breakpoint->flags){
            breakpoint = breakpoint->next;
            continue;
        }

        if((breakpoint->flags & (gba_breakpoint_write_flag | gba_breakpoint_read_flag)) != 0){

            for(int i = 0; i < len; ++i){

                gba_predict_access_t* access = accesses + i;

                if((access->write && (breakpoint->flags & gba_breakpoint_write_flag) != 0) || (!access->write && (breakpoint->flags & gba_breakpoint_read_flag) != 0)){
                    
                    gba_predict_ajust_access(breakpoint_manager->gba,access);

                    size_t absolute_address = -1;

                    if(breakpoint->memory_type == gba_memory_cpu_type){
                        absolute_address = access->address;
                    }
                    else{
                        uint8_t memory_type = gba_memory_type(access->address);

                        if(breakpoint->memory_type == memory_type){
                            absolute_address = gba_memory_type_absolute_address(breakpoint_manager->gba,memory_type,access->address);
                        }
                        else{
                            continue;
                        }
                    }

                    if(breakpoint->address >= absolute_address && breakpoint->address < absolute_address + access->size){
                        gba_pause(breakpoint_manager->gba,true);
                        return true;
                    }
                }
            }
        }

        if((breakpoint->flags & gba_breakpoint_execution_flag) != 0){

            if(breakpoint->memory_type == gba_memory_cpu_type){
                if(breakpoint->address == address){
                    gba_pause(breakpoint_manager->gba,true);
                    return true;
                }
            }
            else{
                uint8_t memory_type = gba_memory_type(address);
                
                if(breakpoint->memory_type == memory_type){
                    
                    size_t absolute_address = gba_memory_type_absolute_address(breakpoint_manager->gba,memory_type,address);
                    
                    if(breakpoint->address == absolute_address){
                        gba_pause(breakpoint_manager->gba,true);
                        return true;
                    }
                }
            }
        }

        breakpoint = breakpoint->next;
    }

    return false;
}


void gba_breakpoint_manager_enable(gba_t* gba,bool enabled){
    gba->breakpoint_manager.enabled = enabled;
    if(enabled){
        gba->breakpoint_manager.last_check_address = gba->cpu.r[15] - ((gba->cpu.cpsr & gba_cpu_thumb_flag) ? 4 : 8);
    }
}


void gba_breakpoint_manager_add(gba_t* gba,gba_breakpoint_t* breakpoint){
    gba_list_add_element(gba->breakpoint_manager.breakpoints,breakpoint,gba_breakpoint_t);
}

void gba_breakpoint_manager_remove(gba_t* gba,gba_breakpoint_t* breakpoint){
    gba_list_remove_element(gba->breakpoint_manager.breakpoints,breakpoint,gba_breakpoint_t);
}

void gba_breakpoint_manager_clear(gba_t* gba){
    gba->breakpoint_manager.breakpoints = NULL;
}


void gba_breakpoint_manager_reset(gba_breakpoint_manager_t* breakpoint_manager){
    breakpoint_manager->last_check_address = -1;
}



void gba_predict_ajust_access(gba_t* gba,gba_predict_access_t* access){
    uint8_t page = access->address >> 24;

    if(access->size == 1){
        if(access->write){
            // CRAM
            if(page == 0x05){
                access->address &= ~0x01;
                access->size = 2;
            }
            // VRAM
            else if(page == 0x06){
                uint32_t address = access->address & gba_vram_address_mask;

                if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

                if((address < 0x10000) || (gba->ppu.lcd_control.bg_mode >= 3 && address < 0x14000)){
                    access->address &= ~0x01;
                    access->size = 2;
                }
            }
        }
    }
    // SRAM
    else if(page == 0x0E || page == 0x0F){
        access->size = 1;
    }
    else{
        if(access->size == 2){
            access->address &= ~0x01;
        }
        else if(access->size == 4){
            access->address &= ~0x03;
        }
    }
}


int gba_predict_arm_single_data_swap(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool byte = opcode & (1 << 22);
    uint8_t rn = (opcode >> 16) & 15;

    uint32_t address = cpu->r[rn];
    uint8_t size = byte ? 1 : 4;

    access[0] = (gba_predict_access_t){.address = address,.size = size,.write = false};
    access[1] = (gba_predict_access_t){.address = address,.size = size,.write = true};

    return 2;
}

int gba_predict_arm_single_data_transfer(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool offset_register = (opcode & (1 << 25)) != 0;
    bool pre = (opcode & (1 << 24)) != 0;
    bool add_offset = (opcode & (1 << 23)) != 0;
    bool byte = (opcode & (1 << 22)) != 0;
    bool load = (opcode & (1 << 20)) != 0;
    uint8_t rn = (opcode >> 16) & 15;

    uint32_t offset = 0;

    if(offset_register){
        uint8_t rm = opcode & 15;
        offset = cpu->r[rm];

        uint8_t shift_type = (opcode >> 5) & 3;

        uint8_t shift = (opcode >> 7) & 31;

        bool carry = cpu->cpsr & gba_cpu_carry_flag;

        switch(shift_type){
            case gba_cpu_logical_shift_left:
                offset = gba_cpu_lsl(offset,shift,&carry);
                break;
            case gba_cpu_logical_shift_right:
                offset = gba_cpu_lsr(offset,!shift ? 32 : shift,&carry);
                break;
            case gba_cpu_arithmetic_shift_right:
                offset = gba_cpu_asr(offset,!shift ? 32 : shift,&carry);
                break;
            case gba_cpu_rotate_shift_right:
                offset = !shift ? gba_cpu_rrx(offset,&carry) : gba_cpu_ror(offset,shift,&carry);
                break;
        }
    }
    else{
        offset = opcode & 0x00000FFF;
    }

    uint32_t address = cpu->r[rn];

    if(!add_offset) offset = -offset;

    if(pre) address += offset;

    uint8_t size = byte ? 1 : 4;

    access[0] = (gba_predict_access_t){.address = address,.size = size,.write = !load};

    return 1;
}

int gba_predict_arm_block_data_transfer(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool pre = (opcode & (1 << 24)) != 0;
    bool add_offset = (opcode & (1 << 23)) != 0;
    bool load = (opcode & (1 << 20)) != 0;
    uint8_t rn = (opcode >> 16) & 15;
    uint16_t list = opcode & 0xFFFF;

    int len = 0;
    uint32_t bytes = 0;

    if(list){
        len = __builtin_popcount(list);
        bytes = len * 4;
    }
    else{
        len = 1;
        bytes = 64;
    }

    uint32_t address = cpu->r[rn];

    if(add_offset){
        if(pre) address += 4;
    }
    else{
        address -= bytes;
        if(!pre) address += 4;
    }

    for(int i = 0; i < len; ++i){
        access[i] = (gba_predict_access_t){.address = address,.size = 4,.write = !load};
        address += 4;
    }

    return len;
}

int gba_predict_arm_halfword_data_transfer(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool pre = (opcode & (1 << 24)) != 0;
    bool add_offset = (opcode & (1 << 23)) != 0;
    bool immediate_offset = (opcode & (1 << 22)) != 0;
    bool load = (opcode & (1 << 20)) != 0;
    uint8_t rn = (opcode >> 16) & 15;
    bool h = (opcode & (1 << 5)) != 0;

    uint32_t offset = 0;

    if(immediate_offset){
        offset = ((opcode >> 4) & 0xF0) | (opcode & 0x0F);
    }
    else{
        uint8_t rm = opcode & 15;
        offset = cpu->r[rm];
    }

    uint32_t address = cpu->r[rn];

    if(!add_offset) offset = -offset;

    if(pre) address += offset;

    uint8_t size = h ? 2 : 1;

    access[0] = (gba_predict_access_t){.address = address,.size = size,.write = !load};

    return 1;
}



int gba_predict_thumb_pc_relative_load(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    uint32_t address = (cpu->r[15] & ~2) + ((opcode & 0xFF) << 2);

    access[0] = (gba_predict_access_t){.address = address,.size = 4,.write = false};

    return 1;
}

int gba_predict_thumb_load_store_with_register_offset(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    uint8_t operation = (opcode >> 10) & 3;
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;

    uint32_t address = cpu->r[rb] + cpu->r[ro];

    switch(operation){
        // STR
        case 0:
            access[0] = (gba_predict_access_t){.address = address,.size = 4,.write = true};
            break;
        // STRB
        case 1:
            access[0] = (gba_predict_access_t){.address = address,.size = 1,.write = true};
            break;
        // LDR
        case 2:
            access[0] = (gba_predict_access_t){.address = address,.size = 4,.write = false};
            break;
        // LDRB
        case 3:
            access[0] = (gba_predict_access_t){.address = address,.size = 1,.write = false};
            break;
    }

    return 1;
}

int gba_predict_thumb_load_store_sign_extended_byte_halfword(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    uint8_t operation = (opcode >> 10) & 3;
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;

    uint32_t address = cpu->r[rb] + cpu->r[ro];

    switch(operation){
        // STRH
        case 0:
            access[0] = (gba_predict_access_t){.address = address,.size = 2,.write = true};
            break;
        // LDSB
        case 1:
            access[0] = (gba_predict_access_t){.address = address,.size = 1,.write = false};
            break;
        // LDRH
        case 2:
            access[0] = (gba_predict_access_t){.address = address,.size = 2,.write = false};
            break;
        // LDSH
        case 3:
            access[0] = (gba_predict_access_t){.address = address,.size = 2,.write = false};
            break;
    }

    return 1;
}

int gba_predict_thumb_load_store_with_immediate_offset(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    uint8_t operation = (opcode >> 11) & 3;
    uint8_t offset = (opcode >> 6) & 31;
    uint8_t rb = (opcode >> 3) & 7;

    switch(operation){
        // STR
        case 0:
            access[0] = (gba_predict_access_t){.address = cpu->r[rb] + (offset << 2),.size = 4,.write = true};
            break;
        // LDR
        case 1:
            access[0] = (gba_predict_access_t){.address = cpu->r[rb] + (offset << 2),.size = 4,.write = false};
            break;
        // STRB
        case 2:
            access[0] = (gba_predict_access_t){.address = cpu->r[rb] + offset,.size = 1,.write = true};
            break;
        // LDRB
        case 3:
            access[0] = (gba_predict_access_t){.address = cpu->r[rb] + offset,.size = 1,.write = false};
            break;
    }

    return 1;
}

int gba_predict_thumb_load_store_halfword(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool load = opcode & (1 << 11);
    uint8_t offset = ((opcode >> 5) & 0x3E);
    uint8_t rb = (opcode >> 3) & 7;

    access[0] = (gba_predict_access_t){.address = cpu->r[rb] + offset,.size = 2,.write = !load};

    return 1;
}

int gba_predict_thumb_sp_relative_load_store(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool load = opcode & (1 << 11);
    uint32_t offset = (opcode & 0xFF) << 2;

    access[0] = (gba_predict_access_t){.address = cpu->r[13] + offset,.size = 4,.write = !load};
    
    return 1;
}

int gba_predict_thumb_push_pop_registers(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool load = opcode & (1 << 11);
    bool r = opcode & (1 << 8);
    uint8_t list = opcode & 0xFF;

    if(!list && !r){
        uint32_t address = cpu->r[13] - (load ? 0 : 64);

        access[0] = (gba_predict_access_t){.address = address,.size = 4,.write = !load};

        return 1;
    }

    int len = __builtin_popcount(list) + r;

    uint32_t address = cpu->r[13] - (load ? 0 : len * 4);

    for(int i = 0; i < len; ++i){
        access[i] = (gba_predict_access_t){.address = address,.size = 4,.write = !load};
        address += 4;
    }

    return len;
}

int gba_predict_thumb_multiple_load_store(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access){
    bool load = opcode & (1 << 11);
    uint8_t rb = (opcode >> 8) & 7;
    uint8_t list = opcode & 0xFF;

    uint32_t address = cpu->r[rb];
    int len = __builtin_popcount(list);

    if(!len) len = 1;

    for(int i = 0; i < len; ++i){
        access[i] = (gba_predict_access_t){.address = address,.size = 4,.write = !load};
        address += 4;
    }

    return len;
}