#pragma once

#include "utils.h"

typedef enum _gba_serial_mode_t {
    gba_serial_normal8_mode,
    gba_serial_normal32_mode,
    gba_serial_multiplayer_mode,
    gba_serial_uart_mode,
    gba_serial_gp_mode,
    gba_serial_joy_bus_mode
} gba_serial_mode_t;

#define gba_serial_fifo_capacity 4

typedef struct _gba_serial_fifo_t {
    uint8_t data[gba_serial_fifo_capacity];
    uint8_t front;
    uint8_t back;
    uint8_t count;
} gba_serial_fifo_t;


typedef struct _gba_serial_t {
    gba_t* gba;

    uint8_t mode;

    uint16_t data[5];

    uint16_t siocnt;
    uint16_t rcnt;

    uint8_t joy_bus_control;
    uint32_t joy_receive_data;
    uint32_t joy_send_data;
    uint8_t joy_status;

    uint8_t uart_send_data;
    uint8_t uart_receive_data;
    gba_serial_fifo_t send_fifo;
    gba_serial_fifo_t receive_fifo;

    uint8_t bits_received;
    uint64_t start_cycle;

    gba_io_descriptor_t register_descriptor;
} gba_serial_t;

#ifdef __cplusplus
extern "C" {
#endif

void gba_serial_init(gba_serial_t* serial,gba_t* gba);

void gba_serial_fifo_push(gba_serial_fifo_t* fifo,uint8_t value);
uint8_t gba_serial_fifo_pop(gba_serial_fifo_t* fifo);
void gba_serial_fifo_clear(gba_serial_fifo_t* fifo);

void gba_serial_transfer(gba_serial_t* serial);

void gba_serial_write_register_byte(void* data,uint8_t value,uint16_t address);
uint8_t gba_serial_read_register_byte(void* data,uint16_t address);

void gba_serial_write_register_halfword(void* data,uint16_t value,uint16_t address);
uint16_t gba_serial_read_register_halfword(void* data,uint16_t address);

void gba_serial_write_register_word(void* data,uint32_t value,uint16_t address);
uint32_t gba_serial_read_register_word(void* data,uint16_t address);

void gba_serial_reset(gba_serial_t* serial);

#ifdef __cplusplus
}
#endif