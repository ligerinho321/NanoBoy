#pragma once

#include "utils.h"

typedef enum _gba_event_id_t {

    gba_event_ppu_hblank,
    gba_event_ppu_end_scanline,
    gba_event_ppu_scanline_match,

    gba_event_apu_sample,
    gba_event_apu_frame_sequencer,
    
    gba_event_dma_ch0_pending,
    gba_event_dma_ch1_pending,
    gba_event_dma_ch2_pending,
    gba_event_dma_ch3_pending,

    gba_event_serial_transfer,

    gba_event_timer_ch0_overflow,
    gba_event_timer_ch1_overflow,
    gba_event_timer_ch2_overflow,
    gba_event_timer_ch3_overflow,

    gba_event_timer_ch0_load_value,
    gba_event_timer_ch1_load_value,
    gba_event_timer_ch2_load_value,
    gba_event_timer_ch3_load_value,

    gba_event_timer_ch0_load_reload_value,
    gba_event_timer_ch1_load_reload_value,
    gba_event_timer_ch2_load_reload_value,
    gba_event_timer_ch3_load_reload_value,

    gba_event_timer_ch0_load_control_value,
    gba_event_timer_ch1_load_control_value,
    gba_event_timer_ch2_load_control_value,
    gba_event_timer_ch3_load_control_value,

    gba_event_interrupt_update_flag,
    gba_event_interrupt_update_register,
    gba_event_interrupt_update_pending_irq,
    gba_event_interrupt_update_irq_line,

    gba_event_id_count,
    gba_event_id_max_count = gba_event_id_count * 2,
} gba_event_id_t;

typedef struct _gba_event_t {
    uint8_t id;
    uint8_t priority;
    uint64_t cycle;
    struct _gba_event_t* next;
} gba_event_t;

typedef struct _gba_schedule_t {
    gba_t* gba;
    gba_event_t buffer[gba_event_id_max_count];
    gba_event_t* avaliable;
    gba_event_t* pending;
} gba_schedule_t;

typedef void (*gba_schedule_callback_t)(gba_t* gba);

extern const gba_schedule_callback_t gba_schedule_callbacks[gba_event_id_count];

#ifdef __cplusplus
extern "C" {
#endif

void gba_schedule_init(gba_schedule_t* schedule,gba_t* gba);

void gba_schedule_clock(gba_schedule_t* schedule,uint64_t next_cycle);

void gba_schedule_add(gba_t* gba,uint8_t id,uint64_t cycle);

void gba_schedule_remove(gba_t* gba,uint8_t id);

void gba_schedule_reset(gba_schedule_t* schedule);

#ifdef __cplusplus
}
#endif