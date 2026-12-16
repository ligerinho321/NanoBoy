#include "timer.h"
#include "gba.h"

static const uint8_t gba_timer_shift[4] = {
    0x00,0x06,0x08,0x0A
};

static const uint32_t gba_prescaler_mask[4] = {
    0x00,0x3F,0xFF,0x3FF,
};


void gba_timer_init(gba_timer_t* timer,gba_t* gba){
    timer->gba = gba;

    timer->register_descriptor = (gba_io_descriptor_t){
        .write_byte = gba_timer_write_register_byte,
        .read_byte = gba_timer_read_register_byte,

        .write_halfword = gba_timer_write_register_halfword,
        .read_halfword = gba_timer_read_register_halfword,

        .write_word = gba_timer_write_register_word,
        .read_word = gba_timer_read_register_word,

        .data = timer
    };
}


void gba_timer_schdule_next_overflow(gba_timer_t* timer,int index){
    gba_timer_counter_t* counter = timer->counter + index;

    gba_schedule_remove(timer->gba,gba_event_timer_ch0_overflow + index);

    if(!counter->control.enabled || counter->control.countup) return;

    uint8_t shift = gba_timer_shift[counter->control.prescaler];

    uint64_t overflow_cycle = counter->start_cycle + ((0x10000 - counter->value) << shift);

    gba_schedule_add(timer->gba,gba_event_timer_ch0_overflow + index,overflow_cycle);
}

void gba_timer_sync(gba_timer_t* timer,int index){
    gba_timer_counter_t* counter = timer->counter + index;
    
    if(!counter->control.enabled || counter->control.countup) return;

    if(timer->gba->cycle <= counter->start_cycle) return;

    uint8_t shift = gba_timer_shift[counter->control.prescaler];

    uint64_t steps = (timer->gba->cycle - counter->start_cycle) >> shift;

    counter->value += steps;

    counter->start_cycle += steps << shift;
}


static void gba_timer_overflow(gba_timer_t* timer,uint8_t index){
    gba_timer_counter_t* counter = timer->counter + index;

    counter->start_cycle = timer->gba->cycle;

    counter->value = counter->reload_value;

    if(counter->control.irq_enabled){
        gba_interrupt_request(timer->gba,gba_interrupt_timer0_flag << index,0);
    }

    gba_pcm_clock(&timer->gba->apu,index);

    if(index < 3){
        gba_timer_counter_t* next = timer->counter + index + 1;
        if(next->control.enabled && next->control.countup && ++next->value == 0){
            gba_timer_overflow(timer,index + 1);
        }
    }

    gba_timer_schdule_next_overflow(timer,index);
}

void gba_timer_ch0_overflow(gba_t* gba){
    gba_timer_overflow(&gba->timer,0);
}

void gba_timer_ch1_overflow(gba_t* gba){
    gba_timer_overflow(&gba->timer,1);
}

void gba_timer_ch2_overflow(gba_t* gba){
    gba_timer_overflow(&gba->timer,2);
}

void gba_timer_ch3_overflow(gba_t* gba){
    gba_timer_overflow(&gba->timer,3);
}


static void gba_timer_load_value(gba_timer_t* timer,uint8_t index){

    gba_timer_sync(timer,index);

    gba_timer_counter_t* counter = timer->counter + index;

    counter->value = counter->reload_value;

    gba_schedule_remove(timer->gba,gba_event_timer_ch0_load_value + index);

    gba_timer_schdule_next_overflow(timer,index);
}

void gba_timer_ch0_load_value(gba_t* gba){
    gba_timer_load_value(&gba->timer,0);
}

void gba_timer_ch1_load_value(gba_t* gba){
    gba_timer_load_value(&gba->timer,1);
}

void gba_timer_ch2_load_value(gba_t* gba){
    gba_timer_load_value(&gba->timer,2);
}

void gba_timer_ch3_load_value(gba_t* gba){
    gba_timer_load_value(&gba->timer,3);
}


static inline void gba_timer_load_reload_value(gba_timer_t* timer,int index){
    gba_timer_counter_t* counter = timer->counter + index;

    counter->reload_value = counter->pending_reload_value;

    gba_schedule_remove(timer->gba,gba_event_timer_ch0_load_reload_value + index);
}

void gba_timer_ch0_load_reload_value(gba_t* gba){
    gba_timer_load_reload_value(&gba->timer,0);
}

void gba_timer_ch1_load_reload_value(gba_t* gba){
    gba_timer_load_reload_value(&gba->timer,1);
}

void gba_timer_ch2_load_reload_value(gba_t* gba){
    gba_timer_load_reload_value(&gba->timer,2);
}

void gba_timer_ch3_load_reload_value(gba_t* gba){
    gba_timer_load_reload_value(&gba->timer,3);
}


static void gba_timer_load_control_value(gba_timer_t* timer,int index){

    gba_timer_sync(timer,index);

    gba_timer_counter_t* counter = timer->counter + index;
    gba_timer_control_t* control = &counter->control;

    control->prescaler = counter->pending_control & 0x03;
    bool new_countup = (index > 0) ? (counter->pending_control & 0x04) != 0x00 : false;
    control->irq_enabled = (counter->pending_control & 0x40) != 0x00;
    bool new_enabled = (counter->pending_control & 0x80) != 0x00;

    uint64_t prescaler_offset = timer->gba->cycle & gba_prescaler_mask[control->prescaler];

    if(!control->enabled && new_enabled){
        gba_schedule_add(timer->gba,gba_event_timer_ch0_load_value + index,timer->gba->cycle + 1);
        counter->start_cycle = timer->gba->cycle - prescaler_offset;
    }
    else if(control->countup && !new_countup && new_enabled){
        counter->start_cycle = timer->gba->cycle - prescaler_offset;
    }

    
    control->countup = new_countup;
    control->enabled = new_enabled;

    gba_timer_schdule_next_overflow(timer,index);

    gba_schedule_remove(timer->gba,gba_event_timer_ch0_load_control_value + index);
}

void gba_timer_ch0_load_control_value(gba_t* gba){
    gba_timer_load_control_value(&gba->timer,0);
}

void gba_timer_ch1_load_control_value(gba_t* gba){
    gba_timer_load_control_value(&gba->timer,1);
}

void gba_timer_ch2_load_control_value(gba_t* gba){
    gba_timer_load_control_value(&gba->timer,2);
}

void gba_timer_ch3_load_control_value(gba_t* gba){
    gba_timer_load_control_value(&gba->timer,3);
}



static inline uint8_t gba_timer_read_counter_lsb(gba_timer_counter_t* counter){
    gba_timer_control_t* control = &counter->control;
    return (
        (control->enabled << 0x07) |
        (control->irq_enabled << 0x06) |
        (control->countup << 0x02) |
        (control->prescaler & 0x03)
    );
}


void gba_timer_write_register_byte(void* data,uint8_t value,uint16_t address){

    gba_timer_t* timer = (gba_timer_t*)data;

    switch(address){
    //  TM0CNT_L     TM1CNT_L     TM2CNT_L     TM3CNT_L
        case 0x0100: case 0x0104: case 0x0108: case 0x010C:
        case 0x0101: case 0x0105: case 0x0109: case 0x010D:
        {
            uint8_t index = (address >> 0x02) & 0x03;
            
            gba_timer_counter_t* counter = timer->counter + index;

            if(address & 0x01){
                counter->pending_reload_value = (value << 0x08) | (counter->pending_reload_value & 0xFF);
            }
            else{
                counter->pending_reload_value = (counter->pending_reload_value & 0xFF00) | value;
            }

            gba_schedule_add(timer->gba,gba_event_timer_ch0_load_reload_value + index,timer->gba->cycle + 1);
            break;
        }
    //  TM0CNT_H     TM1CNT_H     TM2CNT_H     TM3CNT_H
        case 0x0102: case 0x0106: case 0x010A: case 0x010E:
        {
            uint8_t index = (address >> 0x02) & 0x03;
            
            timer->counter[index].pending_control = value;

            gba_schedule_add(timer->gba,gba_event_timer_ch0_load_control_value + index,timer->gba->cycle + 1);
            break;
        }
    }
}

uint8_t gba_timer_read_register_byte(void* data,uint16_t address){

    gba_timer_t* timer = (gba_timer_t*)data;

    uint8_t value = gba_memory_bus_byte(&timer->gba->memory,address);

    switch(address){
    //  TM0CNT_L     TM1CNT_L     TM2CNT_L     TM3CNT_L
        case 0x0100: case 0x0104: case 0x0108: case 0x010C:
        case 0x0101: case 0x0105: case 0x0109: case 0x010D:
        {
            uint8_t index = (address >> 0x02) & 0x03;
            
            gba_timer_sync(timer,index);

            value = (timer->counter[index].value >> ((address & 0x01) << 0x03)) & 0xFF;

            gba_timer_schdule_next_overflow(timer,index);
            break;
        }
    //  TM0CNT_H     TM1CNT_H     TM2CNT_H     TM3CNT_H
        case 0x0102: case 0x0106: case 0x010A: case 0x010E:
        {
            value = gba_timer_read_counter_lsb(timer->counter + ((address >> 0x02) & 0x03));
            break;
        }
        case 0x0103: case 0x0107: case 0x010B: case 0x010F:
        {
            value = 0x00;
            break;
        }
    }
    
    return value;
}


void gba_timer_write_register_halfword(void* data,uint16_t value,uint16_t address){
    gba_timer_t* timer = (gba_timer_t*)data;

    switch(address){
    //  TM0CNT_L     TM1CNT_L     TM2CNT_L     TM3CNT_L
        case 0x0100: case 0x0104: case 0x0108: case 0x010C:
        {
            uint8_t index = (address >> 0x02) & 0x03;

            timer->counter[index].pending_reload_value = value;

            gba_schedule_add(timer->gba,gba_event_timer_ch0_load_reload_value + index,timer->gba->cycle + 1);
            break;
        }
    //  TM0CNT_H     TM1CNT_H     TM2CNT_H     TM3CNT_H
        case 0x0102: case 0x0106: case 0x010A: case 0x010E:
        {
            uint8_t index = (address >> 0x02) & 0x03;
            
            timer->counter[index].pending_control = (value >> 0x00) & 0xFF;

            gba_schedule_add(timer->gba,gba_event_timer_ch0_load_control_value + index,timer->gba->cycle + 1);
            break;
        }
    }
}

uint16_t gba_timer_read_register_halfword(void* data,uint16_t address){
    gba_timer_t* timer = (gba_timer_t*)data;

    uint16_t value = gba_memory_bus_halfword(&timer->gba->memory,address);

    switch(address){
    //  TM0CNT_L     TM1CNT_L     TM2CNT_L     TM3CNT_L
        case 0x0100: case 0x0104: case 0x0108: case 0x010C:
        {
            uint8_t index = (address >> 0x02) & 0x03;
            
            gba_timer_sync(timer,index);

            value = timer->counter[index].value;

            gba_timer_schdule_next_overflow(timer,index);
            break;
        }
    //  TM0CNT_H     TM1CNT_H     TM2CNT_H     TM3CNT_H
        case 0x0102: case 0x0106: case 0x010A: case 0x010E:
        {
            value = gba_timer_read_counter_lsb(timer->counter + ((address >> 0x02) & 0x03));
            break;
        }
    }
    
    return value;
}


void gba_timer_write_register_word(void* data,uint32_t value,uint16_t address){
    gba_timer_t* timer = (gba_timer_t*)data;

    switch(address){
    //  TM0CNT       TM1CNT       TM2CNT       TM3CNT
        case 0x0100: case 0x0104: case 0x0108: case 0x010C:
        {
            uint8_t index = (address >> 0x02) & 0x03;

            gba_timer_counter_t* counter = timer->counter + index;

            counter->pending_reload_value = (value >> 0x00) & 0xFFFF;

            counter->pending_control = (value >> 0x10) & 0xFF;

            gba_schedule_add(timer->gba,gba_event_timer_ch0_load_reload_value + index,timer->gba->cycle + 1);

            gba_schedule_add(timer->gba,gba_event_timer_ch0_load_control_value + index,timer->gba->cycle + 1);
            break;
        }
    }
}

uint32_t gba_timer_read_register_word(void* data,uint16_t address){
    gba_timer_t* timer = (gba_timer_t*)data;

    uint32_t value = gba_memory_bus_word(&timer->gba->memory);

    switch(address){
    //  TM0CNT       TM1CNT       TM2CNT       TM3CNT
        case 0x0100: case 0x0104: case 0x0108: case 0x010C:
        {
            uint8_t index = (address >> 0x02) & 0x03;
            
            gba_timer_sync(timer,index);

            value = (
                (timer->counter[index].value << 0x00) |
                (gba_timer_read_counter_lsb(timer->counter + index) << 0x10)
            );

            gba_timer_schdule_next_overflow(timer,index);
            break;
        }
    }
    
    return value;
}


void gba_timer_reset(gba_timer_t* timer){
    memset(timer->counter,0,sizeof(timer->counter));
}