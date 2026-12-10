#pragma once

#include "utils.h"

typedef enum _gba_interrupt_flag_t {
    gba_interrupt_lcd_vblank_flag = 0x0001,
    gba_interrupt_lcd_hblank_flag = 0x0002,
    gba_interrupt_lcd_lyc_flag    = 0x0004,
    gba_interrupt_timer0_flag     = 0x0008,
    gba_interrupt_timer1_flag     = 0x0010,
    gba_interrupt_timer2_flag     = 0x0020,
    gba_interrupt_timer3_flag     = 0x0040,
    gba_interrupt_serial_flag     = 0x0080,
    gba_interrupt_dma0_flag       = 0x0100,
    gba_interrupt_dma1_flag       = 0x0200,
    gba_interrupt_dma2_flag       = 0x0400,
    gba_interrupt_dma3_flag       = 0x0800,
    gba_interrupt_keypad_flag     = 0x1000,
    gba_interrupt_gamepak_flag    = 0x2000
} gba_interrupt_flag_t;


typedef struct _gba_irq_fifo_entry_t {
    uint16_t flag;
    uint64_t cycle;
} gba_irq_fifo_entry_t;

typedef struct _gba_irq_fifo_t {
    gba_irq_fifo_entry_t data[16];
    uint8_t front;
    uint8_t back;
    uint8_t count;
} gba_irq_fifo_t;

typedef struct _gba_interrupt_t {
    gba_t* gba;

    gba_halfword_t enable;
    gba_halfword_t flag;
    bool master_enabled;

    gba_irq_fifo_t fifo;
    
    gba_halfword_t pending_enable;
    gba_halfword_t pending_flag;
    bool pending_master_enabled;
    
    bool pending_irq;
    bool new_irq_line;
    bool irq_line;
} gba_interrupt_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_interrupt_init(gba_interrupt_t* interrupt,gba_t* gba);

void gba_interrupt_request(gba_t* gba,uint16_t flag,uint8_t delay);

void gba_interrupt_update_flag(gba_interrupt_t* interrupt);
void gba_interrupt_update_register(gba_interrupt_t* interrupt);
void gba_interrupt_update_pending_irq(gba_interrupt_t* interrupt);
void gba_interrupt_update_irq_line(gba_interrupt_t* interrupt);

void gba_interrupt_reset(gba_interrupt_t* interrupt);

#ifdef __cplusplus
}
#endif