#pragma once

#include "utils.h"

typedef enum _gba_dma_addressing_t {
    gba_dma_increment_addressing = 0,
    gba_dma_decrement_addressing = 1,
    gba_dma_fixed_addressing = 2,
    gba_dma_increment_reload_addressing = 3,
    gba_dma_prohibited_addressing = 3
} gba_dma_addressing_t;

typedef enum _gba_dma_trigger_t {
    gba_dma_immediately_trigger = 0,
    gba_dma_vblank_trigger = 1,
    gba_dma_hblank_trigger = 2,
    gba_dma_special_trigger = 3,
    gba_dma_fifo_trigger = 3,
    gba_dma_video_capture_trigger = 3,
} gba_dma_trigger_t;

typedef struct _gba_dma_control_t {
    uint8_t dst : 2;
    uint8_t src : 2;
    bool repeat : 1;
    bool word : 1;
    bool drq : 1;
    uint8_t trigger : 2;
    bool irq_enabled : 1;
    bool enabled;
} gba_dma_control_t;

typedef struct _gba_dma_channel_t {
    uint32_t src_address;
    uint32_t dst_address;
    uint16_t count;
    
    uint32_t latch_src_address;
    uint32_t latch_dst_address;
    uint16_t latch_count;

    uint32_t bus;

    gba_dma_control_t control;
} gba_dma_channel_t;

typedef struct _gba_dma_t {
    gba_t* gba;

    gba_dma_channel_t channel[4];

    bool running;
    uint8_t pending;

    gba_io_descriptor_t register_descriptor;
} gba_dma_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_dma_init(gba_dma_t* dma,gba_t* gba);

void gba_dma_ch0_pending(gba_t* gba);
void gba_dma_ch1_pending(gba_t* gba);
void gba_dma_ch2_pending(gba_t* gba);
void gba_dma_ch3_pending(gba_t* gba);

void gba_dma_trigger_channel(gba_dma_t* dma,uint8_t index,uint8_t trigger);
void gba_dma_trigger(gba_dma_t* dma,uint8_t trigger);

uint64_t gba_dma_execute(gba_dma_t* dma);
void gba_dma_execute_channel(gba_dma_t* dma,uint8_t index);

void gba_dma_write_register_byte(void* data,uint8_t value,uint16_t address);
uint8_t gba_dma_read_register_byte(void* data,uint16_t address);

void gba_dma_write_register_halfword(void* data,uint16_t value,uint16_t address);
uint16_t gba_dma_read_register_halfword(void* data,uint16_t address);

void gba_dma_write_register_word(void* data,uint32_t value,uint16_t address);
uint32_t gba_dma_read_register_word(void* data,uint16_t address);

void gba_dma_reset(gba_dma_t* dma);

#ifdef __cplusplus
}
#endif