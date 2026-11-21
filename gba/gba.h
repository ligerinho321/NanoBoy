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

    gba_breakpoint_manager_t breakpoint_manager;
    
    uint64_t cycle;
} gba_t;

#ifdef __cplusplus
extern "C" {
#endif

gba_t* gba_new();

bool gba_insert_cartridge(gba_t* gba,const char* path);
bool gba_insert_cartridge_from_memory(gba_t* gba,uint8_t* rom,size_t length);
void gba_remove_cartridge(gba_t* gba);

void gba_pause(gba_t* gba,bool paused);

void gba_internal_access(gba_t* gba,int cycles);

void gba_rom_access(gba_t* gba,uint32_t address,uint8_t access,uint8_t width);
void gba_sram_access(gba_t*gba,uint32_t address,uint8_t access);

void gba_execute_frame(gba_t* gba);
void gba_execute_step(gba_t* gba);
void gba_execute_step_frame(gba_t* gba);

void gba_reset(gba_t* gba);

void gba_delete(gba_t* gba);

#ifdef __cplusplus
}
#endif