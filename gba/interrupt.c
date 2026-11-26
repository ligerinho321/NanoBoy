#include "interrupt.h"
#include "gba.h"

void gba_interrupt_init(gba_interrupt_t* interrupt,gba_t* gba){
    interrupt->gba = gba;
}

void gba_interrupt_request(gba_t* gba,uint16_t flag){
    gba_interrupt_t* interrupt = &gba->interrupt;
    interrupt->pending_flag.v |= flag;
    gba_schedule_add(interrupt->gba,gba_event_interrupt_write_register,0,interrupt->gba->cycle + 1);
}

void gba_interrupt_update_irq_line(gba_interrupt_t* interrupt){
    interrupt->irq_line = interrupt->new_irq_line;
    gba_schedule_remove(interrupt->gba,gba_event_interrupt_update_irq_line);
}

void gba_interrupt_update_pending_irq(gba_interrupt_t* interrupt){
    interrupt->pending_irq = interrupt->new_pending_irq;
    gba_schedule_remove(interrupt->gba,gba_event_interrupt_update_pending_irq);
}

void gba_interrupt_write_pending_register(gba_interrupt_t* interrupt){
    interrupt->enable = interrupt->pending_enable;
    interrupt->flag = interrupt->pending_flag;
    interrupt->master_enabled = interrupt->pending_master_enabled;

    bool new_pending_irq = (interrupt->enable.v & interrupt->flag.v) != 0x00;

    if(interrupt->new_pending_irq != new_pending_irq){
        gba_schedule_add(interrupt->gba,gba_event_interrupt_update_pending_irq,0,interrupt->gba->cycle + 1);
        interrupt->new_pending_irq = new_pending_irq;
    }

    bool new_irq_line = new_pending_irq && interrupt->master_enabled;

    if(interrupt->new_irq_line != new_irq_line){
        gba_schedule_add(interrupt->gba,gba_event_interrupt_update_irq_line,0,interrupt->gba->cycle + 2);
        interrupt->new_irq_line = new_irq_line;
    }

    gba_schedule_remove(interrupt->gba,gba_event_interrupt_write_register);
}

void gba_interrupt_reset(gba_interrupt_t* interrupt){
    interrupt->enable.v = 0x00;
    interrupt->flag.v = 0x00;
    interrupt->master_enabled = false;

    interrupt->pending_enable.v = 0x00;
    interrupt->pending_flag.v = 0x00;
    interrupt->pending_master_enabled = false;

    interrupt->new_pending_irq = false;
    interrupt->pending_irq = false;

    interrupt->new_irq_line = false;
    interrupt->irq_line = false;
}