#include "schedule.h"
#include "gba.h"

static const uint8_t gba_event_priority[gba_event_id_count] = {
    3, // PPU HBLANK
    3, // PPU END SCANLINE
    3, // PPU SCANLINE MATCH

    0, // APU SAMPLE
    0, // APU FRAME SEQUENCER

    0,0,0,0, // DMA CHANNEL0-3 PENDING

    3, // SERIAL TRANSFER

    3,3,3,3, // TIMER CHANNEL0-3 OVERFLOW
    4,4,4,4, // TIMER CHANNEL0-3 LOAD VALUE
    5,5,5,5, // TIMER CHANNEL0-3 WRITE RELOAD
    6,6,6,6, // TIMER CHANNEL0-3 WRITE CONTROL

    3, // INTERRUPT UPDATE FLAG
    2, // INTERRUPT UPDATE REGISTER
    1, // INTERRUPT UPDATE PENDING IRQ
    0, // INTERRUPT UPDATE IRQ LINE
};

const gba_schedule_callback_t gba_schedule_callbacks[gba_event_id_count] = {
    gba_ppu_hblank,
    gba_ppu_end_scanline,
    gba_ppu_scanline_match,

    gba_apu_sample,
    gba_apu_frame_sequencer,

    gba_dma_ch0_pending,
    gba_dma_ch1_pending,
    gba_dma_ch2_pending,
    gba_dma_ch3_pending,

    gba_serial_transfer,

    gba_timer_ch0_overflow,
    gba_timer_ch1_overflow,
    gba_timer_ch2_overflow,
    gba_timer_ch3_overflow,

    gba_timer_ch0_load_value,
    gba_timer_ch1_load_value,
    gba_timer_ch2_load_value,
    gba_timer_ch3_load_value,

    gba_timer_ch0_load_reload_value,
    gba_timer_ch1_load_reload_value,
    gba_timer_ch2_load_reload_value,
    gba_timer_ch3_load_reload_value,

    gba_timer_ch0_load_control_value,
    gba_timer_ch1_load_control_value,
    gba_timer_ch2_load_control_value,
    gba_timer_ch3_load_control_value,

    gba_interrupt_update_flag,
    gba_interrupt_update_register,
    gba_interrupt_update_pending_irq,
    gba_interrupt_update_irq_line
};


void gba_schedule_init(gba_schedule_t* schedule,gba_t* gba){
    schedule->gba = gba;
}

void gba_schedule_clock(gba_schedule_t* schedule,uint64_t next_cycle){
    do{ 
        schedule->gba->cycle = schedule->pending->cycle;
        gba_schedule_callbacks[schedule->pending->id](schedule->gba);
    }while(next_cycle >= schedule->pending->cycle);
}

void gba_schedule_add(gba_t* gba,uint8_t id,uint64_t cycle){

    gba_schedule_t* schedule = &gba->schedule;

    gba_schedule_remove(gba,id);

    gba_event_t* event = schedule->avaliable;
    schedule->avaliable = event->next;

    event->id = id;
    event->priority = gba_event_priority[id];
    event->cycle = cycle;

    if(schedule->pending != NULL){

        gba_event_t* prev = NULL;
        gba_event_t* current = schedule->pending;

        while(true){
            if(current == NULL || current->cycle > cycle) break;

            if(current->cycle == cycle && current->priority >= event->priority) break;

            prev = current;
            current = current->next;
        }

        if(prev == NULL){
            schedule->pending = event;
        }
        else{
            prev->next = event;
        }

        event->next = current;
    }
    else{
        schedule->pending = event;
        event->next = NULL;
    }

    gba->next_event_cycle = schedule->pending->cycle;
}

void gba_schedule_remove(gba_t* gba,uint8_t id){
    gba_schedule_t* schedule = &gba->schedule;

    gba_event_t* prev = NULL;
    gba_event_t* current = schedule->pending;
    
    while(current != NULL){
        if(current->id == id){
            if(prev == NULL){
                schedule->pending = current->next;

                if(schedule->pending){
                    gba->next_event_cycle = schedule->pending->cycle;
                }
                else{
                    gba->next_event_cycle = UINT64_MAX;
                }
            }
            else{
                prev->next = current->next;
            }
            current->next = schedule->avaliable;
            schedule->avaliable = current;
            break;
        }
        prev = current;
        current = current->next;
    }
}

void gba_schedule_reset(gba_schedule_t* schedule){
    schedule->pending = NULL;
    schedule->avaliable = schedule->buffer;

    for(int i = 0; i < gba_event_id_max_count; ++i){
        gba_event_t* event = schedule->buffer + i;
        event->next = schedule->buffer + i + 1;
    }

    schedule->buffer[gba_event_id_max_count - 1].next = NULL;
}