#include "interrupt.h"
#include "gba.h"

void gba_interrupt_init(gba_interrupt_t* interrupt,gba_t* gba){
    interrupt->gba = gba;
}


void gba_interrupt_request(gba_t* gba,uint16_t flag,uint8_t delay){
    gba_interrupt_t* interrupt = &gba->interrupt;

    gba_irq_fifo_t* fifo = &interrupt->fifo;

    if(delay > 0){
        uint64_t cycle = interrupt->gba->cycle + delay;

        if(!fifo->count){
            gba_schedule_add(interrupt->gba,gba_event_interrupt_update_flag,cycle);
        }
        else if(fifo->count >= 16){
            fifo->front = (fifo->front + 1) & 15;
            --fifo->count;
        }

        fifo->data[fifo->back] = (gba_irq_fifo_entry_t){
            .flag = flag,
            .cycle = cycle
        };

        fifo->back = (fifo->back + 1) & 15;
        ++fifo->count;
    }
    else{
        interrupt->pending_flag.v |= flag;
        gba_schedule_add(interrupt->gba,gba_event_interrupt_update_register,interrupt->gba->cycle + 1);
    }
}


void gba_interrupt_update_flag(gba_interrupt_t* interrupt){

    gba_schedule_remove(interrupt->gba,gba_event_interrupt_update_flag);

    gba_irq_fifo_t* fifo = &interrupt->fifo;

    bool update = false;

    while(fifo->count > 0){
        gba_irq_fifo_entry_t* entry = fifo->data + fifo->front;

        if(interrupt->gba->cycle >= entry->cycle){
            interrupt->pending_flag.v |= entry->flag;
            fifo->front = (fifo->front + 1) & 15;
            --fifo->count;
            update = true;
        }
        else{
            gba_schedule_add(interrupt->gba,gba_event_interrupt_update_flag,entry->cycle);
            break;
        }
    }

    if(update){
        gba_schedule_add(interrupt->gba,gba_event_interrupt_update_register,interrupt->gba->cycle + 1);
    }
}

void gba_interrupt_update_register(gba_interrupt_t* interrupt){
    
    gba_schedule_remove(interrupt->gba,gba_event_interrupt_update_register);

    interrupt->enable = interrupt->pending_enable;
    interrupt->flag = interrupt->pending_flag;
    interrupt->master_enabled = interrupt->pending_master_enabled;

    gba_schedule_add(interrupt->gba,gba_event_interrupt_update_pending_irq,interrupt->gba->cycle + 1);
}

void gba_interrupt_update_pending_irq(gba_interrupt_t* interrupt){
    
    gba_schedule_remove(interrupt->gba,gba_event_interrupt_update_pending_irq);

    interrupt->pending_irq = (interrupt->enable.v & interrupt->flag.v) != 0;

    interrupt->new_irq_line = interrupt->pending_irq && interrupt->master_enabled;

    gba_schedule_add(interrupt->gba,gba_event_interrupt_update_irq_line,interrupt->gba->cycle + 1);
}

void gba_interrupt_update_irq_line(gba_interrupt_t* interrupt){

    gba_schedule_remove(interrupt->gba,gba_event_interrupt_update_irq_line);

    interrupt->irq_line = interrupt->new_irq_line;
}


void gba_interrupt_reset(gba_interrupt_t* interrupt){
    interrupt->enable.v = 0x00;
    interrupt->flag.v = 0x00;
    interrupt->master_enabled = false;

    interrupt->pending_enable.v = 0x00;
    interrupt->pending_flag.v = 0x00;
    interrupt->pending_master_enabled = false;

    memset(&interrupt->fifo,0x00,sizeof(interrupt->fifo));
    
    interrupt->pending_irq = false;
    interrupt->new_irq_line = false;
    interrupt->irq_line = false;
}