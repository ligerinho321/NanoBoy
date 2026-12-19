#pragma once

#include "utils.h"
#include "cpu.h"
#include "ppu.h"
#include "apu.h"
#include "interrupt.h"
#include "timer.h"
#include "memory.h"
#include "prefetch.h"
#include "dma.h"
#include "keypad.h"
#include "serial.h"
#include "cartridge.h"
#include "boot.h"
#include "schedule.h"

#include "debugger/breakpoint_manager.h"
#include "debugger/disassembler.h"
#include "debugger/memory_type.h"


typedef struct _gba_t {

    bool cartridge_inserted;
    bool paused;

    float speed;
    
    gba_cpu_t cpu;
    gba_ppu_t ppu;
    gba_apu_t apu;
    gba_interrupt_t interrupt;
    gba_timer_t timer;
    gba_memory_t memory;
    gba_prefetch_t prefetch;
    gba_dma_t dma;
    gba_keypad_t keypad;
    gba_serial_t serial;
    gba_cartridge_t cartridge;
    gba_boot_t boot;

    gba_schedule_t schedule;

    frame_timer_t frame_timer;
    gba_breakpoint_manager_t breakpoint_manager;
    
    uint64_t cycle;
    uint64_t next_event_cycle;

    gba_io_descriptor_t register_descriptor;
} gba_t;


#define gba_add_cycles(gba,cycles){                                  \
    gba_t* _gba = gba;                                               \
    uint64_t next_cycle = _gba->cycle + cycles;                      \
    if(__builtin_expect(next_cycle >= _gba->next_event_cycle,0)){    \
        gba_schedule_clock(&_gba->schedule,next_cycle);              \
    }                                                                \
    _gba->cycle = next_cycle;                                        \
}

#ifdef __cplusplus
extern "C" {
#endif

gba_t* gba_new();

bool gba_insert_cartridge(gba_t* gba,const char* path);
bool gba_insert_cartridge_from_memory(gba_t* gba,uint8_t* rom,size_t length);
void gba_remove_cartridge(gba_t* gba);

void gba_set_speed(gba_t* gba,float new_speed);

void gba_pause(gba_t* gba,bool paused);

void gba_execute_frame(gba_t* gba);

void gba_execute_step(gba_t* gba);
void gba_execute_step_scanline(gba_t* gba);
void gba_execute_step_frame(gba_t* gba);

void gba_write_register_byte(void* data,uint8_t value,uint16_t address);
uint8_t gba_read_register_byte(void* data,uint16_t address);

void gba_write_register_halfword(void* data,uint16_t value,uint16_t address);
uint16_t gba_read_register_halfword(void* data,uint16_t address);

void gba_write_register_word(void* data,uint32_t value,uint16_t address);
uint32_t gba_read_register_word(void* data,uint16_t address);

void gba_reset(gba_t* gba);

void gba_delete(gba_t* gba);

#ifdef __cplusplus
}
#endif