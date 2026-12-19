#include "gba.h"

gba_t* gba_new(){
    gba_t* gba = malloc(sizeof(gba_t));

    if(!gba){
        emu_printf_errno(malloc);
        return NULL;
    }

    memset(gba,0x00,sizeof(gba_t));

    gba->speed = 1.0f;

    gba_cpu_init(&gba->cpu,gba);
    gba_ppu_init(&gba->ppu,gba);
    gba_apu_init(&gba->apu,gba);

    gba_interrupt_init(&gba->interrupt,gba);
    gba_timer_init(&gba->timer,gba);
    gba_memory_init(&gba->memory,gba);
    gba_prefetch_init(&gba->prefetch,gba);
    gba_dma_init(&gba->dma,gba);
    gba_keypad_init(&gba->keypad,gba);
    gba_serial_init(&gba->serial,gba);
    gba_cartridge_init(&gba->cartridge,gba);
    gba_boot_init(&gba->boot,gba);
    gba_schedule_init(&gba->schedule,gba);

    frame_timer_init(&gba->frame_timer);
    gba_breakpoint_manager_init(&gba->breakpoint_manager,gba);

    gba->register_descriptor = (gba_io_descriptor_t){
        .write_byte = gba_write_register_byte,
        .read_byte = gba_read_register_byte,

        .write_halfword = gba_write_register_halfword,
        .read_halfword = gba_read_register_halfword,

        .write_word = gba_write_register_word,
        .read_word = gba_read_register_word,

        .data = gba
    };

    gba_memory_init_io(&gba->memory);
    
    return gba;
}


bool gba_insert_cartridge(gba_t* gba,const char* path){
    
    uint8_t* data = NULL;
    size_t length = 0;

    if(!load_file(path,(void**)&data,&length)){
        gba_remove_cartridge(gba);
        return false;
    }

    return gba_insert_cartridge_from_memory(gba,data,length);
}

bool gba_insert_cartridge_from_memory(gba_t* gba,uint8_t* rom,size_t length){
    gba_remove_cartridge(gba);

    if(!gba_cartridge_load(&gba->cartridge,rom,length)){
        return false;
    }

    gba->cartridge_inserted = true;

    gba_reset(gba);

    if(!gba->paused){
        frame_timer_start(&gba->frame_timer);
    }

    return true;
}

void gba_remove_cartridge(gba_t* gba){
    
    gba_cartridge_unload(&gba->cartridge);

    gba->cartridge_inserted = false;

    frame_timer_stop(&gba->frame_timer);
}


void gba_set_speed(gba_t* gba,float new_speed){
    if(new_speed == gba->speed || new_speed < gba_speed_min || new_speed > gba_speed_max) return;

    gba->speed = new_speed;
    
    gba_apu_update_rates(&gba->apu);
}


void gba_pause(gba_t* gba,bool paused){
    if(gba->paused == paused) return;

    gba->paused = paused;

    if(gba->paused){
        // TODO: Sync events
        frame_timer_stop(&gba->frame_timer);
    }
    else{
        if(gba->breakpoint_manager.enabled){
            gba->breakpoint_manager.last_check_address = gba->cpu.pipeline.execute.address;
        }
        frame_timer_start(&gba->frame_timer);
    }
}


void gba_execute_frame(gba_t* gba){
    if(!gba->cartridge_inserted || gba->paused) return;

    uint64_t frame = gba->ppu.frame_count;
    gba_cpu_t* cpu = &gba->cpu;
    gba_breakpoint_manager_t* breakpoint_manager = &gba->breakpoint_manager;

    if(!breakpoint_manager->enabled){
        while(frame == gba->ppu.frame_count){
            gba_cpu_execute(cpu);
        }
    }
    else{
        while(frame == gba->ppu.frame_count){
            if(gba_breakpoint_manager_check(breakpoint_manager)){
                return;
            }
            gba_cpu_execute(cpu);
        }
    }
}


void gba_execute_step(gba_t* gba){
    if(!gba->cartridge_inserted) return;

    gba_pause(gba,true);

    gba_cpu_execute(&gba->cpu);
}

void gba_execute_step_scanline(gba_t* gba){
    if(!gba->cartridge_inserted) return;

    gba_pause(gba,true);

    uint8_t scanline = gba->ppu.scanline;
    gba_cpu_t* cpu = &gba->cpu;

    while(scanline == gba->ppu.scanline){
        gba_cpu_execute(cpu);
    }
}

void gba_execute_step_frame(gba_t* gba){
    if(!gba->cartridge_inserted) return;

    gba_pause(gba,true);

    uint64_t frame = gba->ppu.frame_count;
    gba_cpu_t* cpu = &gba->cpu;
    
    while(frame == gba->ppu.frame_count){
        gba_cpu_execute(cpu);
    }
}


void gba_write_register_byte(void* data,uint8_t value,uint16_t address){
    gba_t* gba = (gba_t*)data;

    switch(address){
        // Interrupt Enable
        case 0x0200:{
            gba->interrupt.pending_enable = (gba->interrupt.pending_enable & 0x3F00) | value;
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        }
        case 0x0201:{
            gba->interrupt.pending_enable = ((value & 0x3F) << 0x08) | (gba->interrupt.pending_enable & 0xFF);
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        }
        // Interrupt Flag
        case 0x0202:{
            gba->interrupt.pending_flag &= ~value;
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        }
        case 0x0203:{
            gba->interrupt.pending_flag &= ~((value & 0x3F) << 0x08);
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        }

        // WaitState Control
        case 0x0204: gba_memory_write_waitstate_control_lsb(&gba->memory,value); break;
        case 0x0205: gba_memory_write_waitstate_control_msb(&gba->memory,value); break;
        case 0x0206: break;
        case 0x0207: break;

        // Interrupt Master Enable
        case 0x0208:{
            gba->interrupt.pending_master_enabled = (value & 0x01) != 0x00;
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        }
        case 0x0209: break;
        case 0x020A: break;
        case 0x020B: break;

        // Post Boot
        case 0x0300:
            if(gba->cpu.r[15] < gba_boot_length){
                gba->memory.post_boot |= (value & 0x01) != 0;
            }
            break;
        // Low Power Mode Control
        case 0x0301:
            if(gba->cpu.r[15] < gba_boot_length){
                if(value & 0x80){
                    printf("Start STOP\n");
                }
                else{
                    gba->cpu.halted = true;
                }
            }
            break;
        case 0x0302: break;
        case 0x0303: break;
    }
}

uint8_t gba_read_register_byte(void* data,uint16_t address){
    gba_t* gba = (gba_t*)data;

    uint8_t value = gba_memory_bus_byte(&gba->memory,address);

    switch(address){
        // Interrupt Enable
        case 0x0200: value = (gba->interrupt.enable >> 0x00) & 0xFF; break;
        case 0x0201: value = (gba->interrupt.enable >> 0x08) & 0x3F; break;
        // Interrupt Flag
        case 0x0202: value = (gba->interrupt.flag >> 0x00) & 0xFF; break;
        case 0x0203: value = (gba->interrupt.flag >> 0x08) & 0x3F; break;

        // WaitState Control
        case 0x0204: value = gba_memory_read_waitstate_control_lsb(&gba->memory); break;
        case 0x0205: value = gba_memory_read_waitstate_control_msb(&gba->memory); break;
        case 0x0206: value = 0x00; break;
        case 0x0207: value = 0x00; break;

        // Interrupt Master Enable
        case 0x0208: value = gba->interrupt.master_enabled; break;
        case 0x0209: value = 0x00; break;
        case 0x020A: value = 0x00; break;
        case 0x020B: value = 0x00; break;

        // Post Boot
        case 0x0300: value = gba->memory.post_boot; break;
        // Low Power Mode Control
        case 0x0301: value = 0x00; break;
        case 0x0302: value = 0x00; break;
        case 0x0303: value = 0x00; break;
    }

    return value;
}


void gba_write_register_halfword(void* data,uint16_t value,uint16_t address){
    gba_t* gba = (gba_t*)data;

    switch(address){
        // Interrupt Enable
        case 0x0200:
            gba->interrupt.pending_enable = value & 0x3FFF;
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        // Interrupt Flag
        case 0x0202:
            gba->interrupt.pending_flag &= ~(value & 0x3FFF);
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;

        // WaitState Control
        case 0x0204:
            gba_memory_write_waitstate_control_lsb(&gba->memory,(value >> 0x00) & 0xFF);
            gba_memory_write_waitstate_control_msb(&gba->memory,(value >> 0x08) & 0xFF);
            break;
        case 0x0206:
            break;

        // Interrupt Master Enable
        case 0x0208:
            gba->interrupt.pending_master_enabled = (value & 0x01) != 0x00;
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;
        case 0x020A:
            break;

        // Post Boot / Low Power Mode Control
        case 0x0300:
            if(gba->cpu.r[15] < gba_boot_length){

                gba->memory.post_boot |= (value & 0x0001) != 0;
    
                if(value & 0x8000){
                    printf("Start STOP\n");
                }
                else{
                    gba->cpu.halted = true;
                }
            }
            break;
        case 0x0302:
            break;
    }
}

uint16_t gba_read_register_halfword(void* data,uint16_t address){
    gba_t* gba = (gba_t*)data;

    uint16_t value = gba_memory_bus_halfword(&gba->memory,address);

    switch(address){
        // Interrupt Enable
        case 0x0200: value = gba->interrupt.enable & 0x3FFF; break;
        // Interrupt Flag
        case 0x0202: value = gba->interrupt.flag & 0x3FFF; break;

        // WaitState Control
        case 0x0204:
            value = (
                (gba_memory_read_waitstate_control_lsb(&gba->memory) << 0x00) |
                (gba_memory_read_waitstate_control_msb(&gba->memory) << 0x08)
            );
            break;
        case 0x0206: value = 0x00; break;

        // Interrupt Master Enable
        case 0x0208: value = gba->interrupt.master_enabled; break;
        case 0x020A: value = 0x00; break;

        // Post Boot / Low Power Mode Control
        case 0x0300: value = gba->memory.post_boot; break;
        case 0x0302: value = 0x00; break;
    }

    return value;
}


void gba_write_register_word(void* data,uint32_t value,uint16_t address){
    gba_t* gba = (gba_t*)data;

    switch(address){
        // Interrupt Enable / Interrupt Flag
        case 0x0200:
            gba->interrupt.pending_enable = ((value >> 0x00) & 0x3FFF);
            gba->interrupt.pending_flag &= ~((value >> 0x10) & 0x3FFF);
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;

        // WaitState Control
        case 0x0204:
            gba_memory_write_waitstate_control_lsb(&gba->memory,(value >> 0x00) & 0xFF);
            gba_memory_write_waitstate_control_msb(&gba->memory,(value >> 0x08) & 0xFF);
            break;

        // Interrupt Master Enable
        case 0x0208:
            gba->interrupt.pending_master_enabled = (value & 0x01) != 0x00;
            gba_schedule_add(gba,gba_event_interrupt_update_register,gba->cycle + 1);
            break;

        // Post Boot / Low Power Mode Control
        case 0x0300:
            if(gba->cpu.r[15] < gba_boot_length){

                gba->memory.post_boot |= (value & 0x0001) != 0;
    
                if(value & 0x8000){
                    printf("Start STOP\n");
                }
                else{
                    gba->cpu.halted = true;
                }
            }
            break;
    }
}

uint32_t gba_read_register_word(void* data,uint16_t address){
    gba_t* gba = (gba_t*)data;

    uint32_t value = gba_memory_bus_word(&gba->memory);

    switch(address){
        // Interrupt Enable / Interrupt Flag
        case 0x0200:
            value = (
                ((gba->interrupt.enable & 0x3FFF) << 0x00) |
                ((gba->interrupt.flag & 0x3FFF) << 0x10)
            );
            break;

        // WaitState Control
        case 0x0204:
            value = (
                (gba_memory_read_waitstate_control_lsb(&gba->memory) << 0x00) |
                (gba_memory_read_waitstate_control_msb(&gba->memory) << 0x08)
            );
            break;

        // Interrupt Master Enable
        case 0x0208: value = gba->interrupt.master_enabled; break;

        // Post Boot / Low Power Mode Control
        case 0x0300: value = gba->memory.post_boot; break;
    }

    return value;
}


void gba_reset(gba_t* gba){

    gba_boot_update(&gba->boot);

    gba->cycle = 0;
    gba->next_event_cycle = UINT64_MAX;

    gba_schedule_reset(&gba->schedule);

    gba_ppu_reset(&gba->ppu);
    gba_apu_reset(&gba->apu,true);
    gba_interrupt_reset(&gba->interrupt);
    gba_timer_reset(&gba->timer);
    gba_memory_reset(&gba->memory);
    gba_prefetch_reset(&gba->prefetch);
    gba_dma_reset(&gba->dma);
    gba_keypad_reset(&gba->keypad);
    gba_serial_reset(&gba->serial);
    gba_cartridge_reset(&gba->cartridge);
    gba_boot_reset(&gba->boot);
    gba_cpu_reset(&gba->cpu);
    
    gba_breakpoint_manager_reset(&gba->breakpoint_manager);
}


void gba_delete(gba_t* gba){
    gba_remove_cartridge(gba);
    
    gba_apu_free(&gba->apu);

    free(gba);
}