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

void gba_execute_step_frame(gba_t* gba){
    if(!gba->cartridge_inserted) return;

    gba_pause(gba,true);

    uint64_t frame = gba->ppu.frame_count;
    gba_cpu_t* cpu = &gba->cpu;
    
    while(frame == gba->ppu.frame_count){
        gba_cpu_execute(cpu);
    }
}


void gba_reset(gba_t* gba){

    gba_boot_update(&gba->boot);

    gba->cycle = 0;

    gba_schedule_reset(&gba->schedule);

    gba_cpu_reset(&gba->cpu);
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

    gba_breakpoint_manager_reset(&gba->breakpoint_manager);
    
    gba_cpu_reload_pipeline(&gba->cpu);
}


void gba_delete(gba_t* gba){
    gba_remove_cartridge(gba);
    
    gba_apu_free(&gba->apu);

    free(gba);
}