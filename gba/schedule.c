#include "schedule.h"
#include "gba.h"

static const uint8_t gba_event_priority[gba_event_id_count] = {
    3, // PPU HBLANK
    3, // PPU END SCANLINE
    3, // PPU SCANLINE MATCH

    0, // APU FRAME SEQUENCER
    0, // APU SAMPLE

    0,0,0,0, // DMA0-3 PENDING

    3, // SERIAL TRANSFER

    3,3,3,3, // TIMER0-3 OVERFLOW
    4,4,4,4, // TIMER0-3 LOAD VALUE
    5,5,5,5, // TIMER0-3 WRITE RELOAD
    6,6,6,6, // TIMER0-3 WRITE CONTROL

    3, // INTERRUPT UPDATE FLAG
    2, // INTERRUPT UPDATE REGISTER
    1, // INTERRUPT UPDATE PENDING IRQ
    0, // INTERRUPT UPDATE IRQ LINE
};


void gba_schedule_init(gba_schedule_t* schedule,gba_t* gba){
    schedule->gba = gba;
}

void gba_schedule_run(gba_t* gba,int cycles){
    
    gba_schedule_t* schedule = &gba->schedule;

    uint64_t target_cycle = gba->cycle + cycles;

    while(true){
        gba_event_t* event = schedule->pending;

        if(event == NULL || event->cycle > target_cycle) break;

        assert(event->cycle >= gba->cycle);

        gba->cycle = event->cycle;

        switch(event->id){
            case gba_event_ppu_hblank:
                gba_ppu_hblank(&gba->ppu);
                break;
            case gba_event_ppu_end_scanline:
                gba_ppu_end_scanline(&gba->ppu);
                break;
            case gba_event_ppu_scanline_match:
                gba_ppu_scanline_match(&gba->ppu);
                break;
            case gba_event_apu_frame_sequencer:
                gba_apu_frame_sequencer_clock(&gba->apu);
                break;
            case gba_event_apu_sample:
                gba_apu_sample(&gba->apu);
                break;
            case gba_event_dma0_pending:
            case gba_event_dma1_pending:
            case gba_event_dma2_pending:
            case gba_event_dma3_pending:
            {
                uint8_t index = event->id - gba_event_dma0_pending;
                gba->dma.channel[index].pending = true;
                gba_schedule_remove(gba,event->id);
                break;
            }
            case gba_event_serial_transfer:
                gba_serial_transfer(&gba->serial);
                break;
            case gba_event_timer0_overflow:
            case gba_event_timer1_overflow:
            case gba_event_timer2_overflow:
            case gba_event_timer3_overflow:
            {
                uint8_t index = event->id - gba_event_timer0_overflow;
                gba_timer_overflow(&gba->timer,index);
                gba_timer_schdule_next_overflow(&gba->timer,index);
                break;
            }
            case gba_event_timer0_load_value:
            case gba_event_timer1_load_value:
            case gba_event_timer2_load_value:
            case gba_event_timer3_load_value:{
                uint8_t index = event->id - gba_event_timer0_load_value;
                gba_timer_load_pending_value(&gba->timer,index);
                break;
            }
            case gba_event_timer0_write_reload:
            case gba_event_timer1_write_reload:
            case gba_event_timer2_write_reload:
            case gba_event_timer3_write_reload:
            {
                uint8_t index = event->id - gba_event_timer0_write_reload;
                gba_timer_write_pending_reload_value(&gba->timer,index);
                break;
            }
            case gba_event_timer0_write_control:
            case gba_event_timer1_write_control:
            case gba_event_timer2_write_control:
            case gba_event_timer3_write_control:
            {
                uint8_t index = event->id - gba_event_timer0_write_control;
                gba_timer_write_pending_control(&gba->timer,index);
                break;
            }
            case gba_event_interrupt_update_flag:
                gba_interrupt_update_flag(&gba->interrupt);
                break;
            case gba_event_interrupt_update_register:
                gba_interrupt_update_register(&gba->interrupt);
                break;
            case gba_event_interrupt_update_pending_irq:
                gba_interrupt_update_pending_irq(&gba->interrupt);
                break;
            case gba_event_interrupt_update_irq_line:
                gba_interrupt_update_irq_line(&gba->interrupt);
                break;
            default:
                gba_schedule_remove(gba,event->id);
                break;
        }
    }

    gba->cycle = target_cycle;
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
}

void gba_schedule_remove(gba_t* gba,uint8_t id){
    gba_schedule_t* schedule = &gba->schedule;

    gba_event_t* prev = NULL;
    gba_event_t* current = schedule->pending;
    
    while(current != NULL){
        if(current->id == id){
            if(prev == NULL){
                schedule->pending = current->next;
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

    for(int i = 0; i < gba_event_id_count; ++i){
        gba_event_t* event = schedule->buffer + i;
        event->next = schedule->buffer + i + 1;
    }

    schedule->buffer[gba_event_id_count - 1].next = NULL;
}