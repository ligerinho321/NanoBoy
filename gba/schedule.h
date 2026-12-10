#pragma once

#include "utils.h"

typedef enum _gba_event_id_t {

    gba_event_ppu_hblank,
    gba_event_ppu_end_scanline,
    gba_event_ppu_scanline_match,
    
    gba_event_apu_frame_sequencer,
    gba_event_apu_sample,
    
    gba_event_dma0_pending,
    gba_event_dma1_pending,
    gba_event_dma2_pending,
    gba_event_dma3_pending,

    gba_event_serial_transfer,

    gba_event_timer0_overflow,
    gba_event_timer1_overflow,
    gba_event_timer2_overflow,
    gba_event_timer3_overflow,

    gba_event_timer0_load_value,
    gba_event_timer1_load_value,
    gba_event_timer2_load_value,
    gba_event_timer3_load_value,

    gba_event_timer0_write_reload,
    gba_event_timer1_write_reload,
    gba_event_timer2_write_reload,
    gba_event_timer3_write_reload,

    gba_event_timer0_write_control,
    gba_event_timer1_write_control,
    gba_event_timer2_write_control,
    gba_event_timer3_write_control,

    gba_event_interrupt_update_flag,
    gba_event_interrupt_update_register,
    gba_event_interrupt_update_pending_irq,
    gba_event_interrupt_update_irq_line,

    gba_event_id_count,
} gba_event_id_t;

typedef struct _gba_event_t {
    uint8_t id;
    uint8_t priority;
    uint64_t cycle;
    struct _gba_event_t* next;
} gba_event_t;

typedef struct _gba_schedule_t {
    gba_t* gba;
    gba_event_t buffer[gba_event_id_count];
    gba_event_t* avaliable;
    gba_event_t* pending;
} gba_schedule_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_schedule_init(gba_schedule_t* schedule,gba_t* gba);

void gba_schedule_run(gba_t* gba,int cycles);

void gba_schedule_add(gba_t* gba,uint8_t id,uint64_t cycle);

void gba_schedule_remove(gba_t* gba,uint8_t id);

void gba_schedule_reset(gba_schedule_t* schedule);

#ifdef __cplusplus
}
#endif