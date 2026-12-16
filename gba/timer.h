#pragma once

#include "utils.h"

typedef struct _gba_timer_control_t{
    uint8_t prescaler;
    bool countup;
    bool irq_enabled;
    bool enabled;
} gba_timer_control_t;

typedef struct _gba_timer_counter_t {
    uint64_t start_cycle;

    uint16_t pending_reload_value;
    uint8_t pending_control;

    uint16_t value;
    uint16_t reload_value;
    gba_timer_control_t control;
} gba_timer_counter_t;

typedef struct _gba_timer_t {
    gba_t* gba;
    
    gba_timer_counter_t counter[4];

    gba_io_descriptor_t register_descriptor;
} gba_timer_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_timer_init(gba_timer_t* timer,gba_t* gba);


void gba_timer_ch0_overflow(gba_t* gba);
void gba_timer_ch1_overflow(gba_t* gba);
void gba_timer_ch2_overflow(gba_t* gba);
void gba_timer_ch3_overflow(gba_t* gba);

void gba_timer_ch0_load_value(gba_t* gba);
void gba_timer_ch1_load_value(gba_t* gba);
void gba_timer_ch2_load_value(gba_t* gba);
void gba_timer_ch3_load_value(gba_t* gba);

void gba_timer_ch0_load_reload_value(gba_t* gba);
void gba_timer_ch1_load_reload_value(gba_t* gba);
void gba_timer_ch2_load_reload_value(gba_t* gba);
void gba_timer_ch3_load_reload_value(gba_t* gba);

void gba_timer_ch0_load_control_value(gba_t* gba);
void gba_timer_ch1_load_control_value(gba_t* gba);
void gba_timer_ch2_load_control_value(gba_t* gba);
void gba_timer_ch3_load_control_value(gba_t* gba);


void gba_timer_schdule_next_overflow(gba_timer_t* timer,int index);
void gba_timer_sync(gba_timer_t* timer,int index);

void gba_timer_write_register_byte(void* data,uint8_t value,uint16_t address);
uint8_t gba_timer_read_register_byte(void* data,uint16_t address);

void gba_timer_write_register_halfword(void* data,uint16_t value,uint16_t address);
uint16_t gba_timer_read_register_halfword(void* data,uint16_t address);

void gba_timer_write_register_word(void* data,uint32_t value,uint16_t address);
uint32_t gba_timer_read_register_word(void* data,uint16_t address);

void gba_timer_reset(gba_timer_t* timer);

#ifdef __cplusplus
}
#endif