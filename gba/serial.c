#include "serial.h"
#include "gba.h"

enum{
    rcnt_sc_flag = 0x0001,
    rcnt_sd_flag = 0x0002,
    rcnt_si_flag = 0x0004,
    rcnt_so_flag = 0x0008,
    rcnt_mode_flag = 0xC000,

    siocnt_shift_clock_flag = 0x0001,
    siocnt_internal_shift_clock_flag = 0x0002,
    siocnt_si_flag = 0x0004,
    siocnt_so_flag = 0x0008,
    siocnt_start_flag = 0x0080,
    siocnt_normal_data_length_flag = 0x1000,

    siocnt_si_terminal_flag = 0x0004,
    siocnt_sd_terminal_flag = 0x0008,
    siocnt_multiplayer_id_flag = 0x0030,
    siocnt_multiplayer_error_flag = 0x0040,

    siocnt_bound_rate_flag = 0x0003,
    siocnt_cts_flag = 0x0004,
    siocnt_parity_control_flag = 0x0008,
    siocnt_send_fifo_full_flag = 0x0010,
    siocnt_receive_fifo_empty_flag = 0x0020,
    siocnt_error_flag = 0x0040,
    siocnt_uart_data_length_flag = 0x0080,
    siocnt_fifo_enabled_flag = 0x0100,
    siocnt_parity_enabled_flag = 0x0200,
    siocnt_send_enabled_flag = 0x0400,
    siocnt_receive_enabled_flag = 0x0800,
    siocnt_mode_flag = 0x3000,
    siocnt_irq_enabled_flag = 0x4000
};


void gba_serial_init(gba_serial_t* serial,gba_t* gba){
    serial->gba = gba;
}


void gba_serial_fifo_push(gba_serial_fifo_t* fifo,uint8_t value){
    if(fifo->count < gba_serial_fifo_capacity){
        fifo->data[fifo->back] = value;
        fifo->back = (fifo->back + 1) % gba_serial_fifo_capacity;
        ++fifo->count;
    }
}

uint8_t gba_serial_fifo_pop(gba_serial_fifo_t* fifo){
    uint8_t value = 0;
    if(fifo->count > 0){
        value = fifo->data[fifo->front];
        fifo->front = (fifo->front + 1) % gba_serial_fifo_capacity;
        --fifo->count;
    }
    return value;
}

void gba_serial_fifo_clear(gba_serial_fifo_t* fifo){
    fifo->count = 0;
    fifo->front = 0;
    fifo->back = 0;
}


void gba_serial_transfer(gba_serial_t* serial){
    if(serial->mode != gba_serial_normal8_mode && serial->mode != gba_serial_normal32_mode) return;

    if(!(serial->siocnt.v & siocnt_start_flag) || !(serial->siocnt.v & siocnt_shift_clock_flag)) return;

    if(serial->start_cycle >= serial->gba->cycle) return;

    // 16MHZ / 256KHZ -> 64 cycles per bit
    // 16MHZ / 2MHZ   ->  8 cycles per bit

    uint8_t shift = (serial->siocnt.v & siocnt_internal_shift_clock_flag) ? 3 : 6;

    uint8_t length = (serial->siocnt.v & siocnt_normal_data_length_flag) ? 32 : 8;

    uint64_t cycles = serial->gba->cycle - serial->start_cycle;

    uint32_t steps = cycles >> shift;

    if(length == 32){
        uint32_t value = ((uint32_t)serial->data[1].v << 16) | serial->data[0].v;

        for(uint32_t i = 0; i < steps; ++i){

            bool send_bit = (value & 0x80000000) != 0;
            bool receive_bit = (serial->rcnt.v & rcnt_si_flag) != 0;

            value = (value << 1) | receive_bit;

            if(send_bit){
                serial->rcnt.v |= rcnt_so_flag;
            }
            else{
                serial->rcnt.v &= ~rcnt_so_flag;
            }
        }

        serial->data[1].v = value >> 16;
        serial->data[0].v = value;
    }
    else{
        uint8_t value = serial->data[4].b[0];

        for(uint32_t i = 0; i < steps; ++i){
            
            bool send_bit = (value & 0x80) != 0;
            bool receive_bit = (serial->rcnt.v & rcnt_si_flag) != 0;

            value = (value << 1) | receive_bit;
            
            if(send_bit){
                serial->rcnt.v |= rcnt_so_flag;
            }
            else{
                serial->rcnt.v &= ~rcnt_so_flag;
            }
        }

        serial->data[4].b[0] = value;
    }


    serial->bits_received += steps;

    if(serial->bits_received >= length){
        
        serial->siocnt.v &= ~siocnt_start_flag;

        if(serial->siocnt.v & siocnt_so_flag){
            serial->rcnt.v |= rcnt_so_flag;
        }
        else{
            serial->rcnt.v &= ~rcnt_so_flag;
        }

        if(serial->siocnt.v & siocnt_irq_enabled_flag){
            gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
        }

        gba_schedule_remove(serial->gba,gba_event_serial_transfer);
    }
    else{
        serial->start_cycle += (uint64_t)steps << shift;
    }
}


static void gba_serial_update_mode(gba_serial_t* serial,uint8_t bits){
    if(bits & 8){
        if(bits & 4){
            serial->mode = gba_serial_joy_bus_mode;

            serial->rcnt.v &= ~(rcnt_sd_flag | rcnt_sc_flag);
            serial->rcnt.v |= (rcnt_so_flag | rcnt_si_flag);
        }
        else{
            serial->mode = gba_serial_gp_mode;
        }
    }
    else{
        switch(bits & 3){
            case 0x00:
            case 0x01:
            {
                serial->mode = gba_serial_normal8_mode + (bits & 1);

                serial->siocnt.v |= siocnt_si_flag;

                // Does changing the mode clear the start bit?
                serial->siocnt.v &= ~siocnt_start_flag;

                serial->rcnt.v &= ~rcnt_sd_flag;
                serial->rcnt.v |= (rcnt_so_flag | rcnt_si_flag | rcnt_sc_flag);
                break;
            }
            case 0x02:
            {
                serial->mode = gba_serial_multiplayer_mode;

                serial->siocnt.v |= siocnt_sd_terminal_flag | siocnt_si_terminal_flag;

                // Does changing the mode clear the start bit?
                serial->siocnt.v &= ~siocnt_start_flag;

                serial->siocnt.v &= ~(siocnt_multiplayer_error_flag | siocnt_multiplayer_id_flag);

                // In Multiplayer mode, when nothing is connected, the pins remain at a high level.
                serial->rcnt.v |= (rcnt_so_flag | rcnt_si_flag | rcnt_sd_flag | rcnt_sc_flag);
                break;
            }
            case 0x03:
            {
                serial->mode = gba_serial_uart_mode;
                
                serial->siocnt.v &= ~(siocnt_error_flag | siocnt_receive_fifo_empty_flag | siocnt_send_fifo_full_flag);

                serial->siocnt.v |= (
                    ((serial->send_fifo.count >= gba_serial_fifo_capacity) ? siocnt_send_fifo_full_flag : 0x00) |
                    ((!serial->receive_fifo.count) ? siocnt_receive_fifo_empty_flag : 0x00)
                );

                // In UART mode, when nothing is connected, the pins remain at a high level.
                serial->rcnt.v |= (rcnt_so_flag | rcnt_si_flag | rcnt_sd_flag | rcnt_sc_flag);
                break;
            }
        }
    }

    // Are the data registers reset when the mode changes?
    memset(serial->data,0,sizeof(serial->data));

    gba_schedule_remove(serial->gba,gba_event_serial_transfer);
}


static inline void gba_serial_write_siocnt(gba_serial_t* serial,uint16_t value){

    if((value & siocnt_mode_flag) != (serial->rcnt.v & siocnt_mode_flag)){
        uint8_t bits = ((serial->rcnt.v >> 12) & 12) | ((value >> 12) & 3);
        gba_serial_update_mode(serial,bits);
    }

    switch(serial->mode){
        case gba_serial_normal8_mode:
        case gba_serial_normal32_mode:{
            value &= 0x7F8B;

            bool old_start = serial->siocnt.v & siocnt_start_flag;
            bool new_start = value & siocnt_start_flag;

            if(!new_start){
                if(value & siocnt_so_flag){
                    serial->rcnt.v |= rcnt_so_flag;
                }
                else{
                    serial->rcnt.v &= ~rcnt_so_flag;
                }
            }

            if(old_start != new_start){

                if(new_start && (value & siocnt_shift_clock_flag)){
                    serial->bits_received = 0;

                    serial->start_cycle = serial->gba->cycle + 6;

                    uint8_t shift = (value & siocnt_internal_shift_clock_flag) ? 3 : 6;

                    uint8_t length = (value & siocnt_normal_data_length_flag) ? 32 : 8;

                    uint64_t transfer_end_cycle = serial->start_cycle + (length << shift);

                    gba_schedule_add(serial->gba,gba_event_serial_transfer,transfer_end_cycle);
                }
                else{
                    gba_schedule_remove(serial->gba,gba_event_serial_transfer);
                }
            }

            serial->siocnt.v = (serial->siocnt.v & ~0x7F8B) | value;
            break;
        }
        case gba_serial_multiplayer_mode:{
            value &= 0x7F83;

            bool old_start = serial->siocnt.v & siocnt_start_flag;
            bool new_start = value & siocnt_start_flag;

            if(old_start != new_start){
                if(new_start){
                    serial->data[0].v = 0xFFFF;
                    serial->data[1].v = 0xFFFF;
                    serial->data[2].v = 0xFFFF;
                    serial->data[3].v = 0xFFFF;
                }
                else{

                }
            }

            serial->siocnt.v = (serial->siocnt.v & ~0x7F83) | value;
            break;
        }
        case gba_serial_uart_mode:{
            value &= 0x7F8F;

            if((serial->siocnt.v & siocnt_fifo_enabled_flag) && !(value & siocnt_fifo_enabled_flag)){
                
                serial->siocnt.v &= ~siocnt_send_fifo_full_flag;

                if(!(serial->siocnt.v & siocnt_receive_fifo_empty_flag)){

                    serial->siocnt.v |= siocnt_receive_fifo_empty_flag;

                    if(serial->siocnt.v & siocnt_irq_enabled_flag){
                        gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
                    }
                }

                gba_serial_fifo_clear(&serial->send_fifo);
                gba_serial_fifo_clear(&serial->receive_fifo);
            }

            serial->siocnt.v = (serial->siocnt.v & ~0x7F8F) | value;
            break;
        }
        case gba_serial_gp_mode:
        case gba_serial_joy_bus_mode:{
            value &= 0x7F8F;

            serial->siocnt.v = value;
            break;
        }
    }
}

static uint8_t gba_serial_read_siocnt_lsb(gba_serial_t* serial){
    return serial->siocnt.b[0];
}

static uint8_t gba_serial_read_siocnt_msb(gba_serial_t* serial){
    uint8_t value = serial->siocnt.b[1];

    if(serial->mode == gba_serial_uart_mode){
        //The error flag is automatically reset when reading from SIOCNT register.
        serial->siocnt.v &= ~0x40;
    }
    
    return value;
}


static inline void gba_serial_write_rcnt(gba_serial_t* serial,uint16_t value){
    
    if((value & rcnt_mode_flag) != (serial->rcnt.v & rcnt_mode_flag)){
        uint8_t bits = ((value >> 12) & 12) | ((serial->siocnt.v >> 12) & 3);
        gba_serial_update_mode(serial,bits);
    }

    if(serial->mode == gba_serial_gp_mode){
        uint8_t mask = (value >> 0x04) & 0x0F;
        
        serial->rcnt.v = (value & mask) | (serial->rcnt.v & ~mask);
    }

    serial->rcnt.v = (value & 0xC1F0) | (serial->rcnt.v & 0x0F);
}

static inline uint8_t gba_serial_read_rcnt_lsb(gba_serial_t* serial){
    if(serial->mode == gba_serial_gp_mode){
        uint8_t mask = serial->rcnt.b[0] >> 0x04;
        return (serial->rcnt.b[0] & 0xF0) | (serial->rcnt.b[0] & mask) | (0x0F & ~mask);
    }
    else{
        return serial->rcnt.b[0];
    }
}

static inline uint8_t gba_serial_read_rcnt_msb(gba_serial_t* serial){
    return serial->rcnt.b[1];
}



void gba_serial_write_register1_raw(gba_serial_t* serial,uint8_t value,uint32_t address){
    switch(address){
        case 0x04000120:
        case 0x04000121:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[0].b[address & 1] = value;
            }
            break;
        case 0x04000122:
        case 0x04000123:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[1].b[address & 1] = value;
            }
            break;

        case 0x04000124: break;
        case 0x04000125: break;

        case 0x04000126: break;
        case 0x04000127: break;

        case 0x04000128: gba_serial_write_siocnt(serial,(serial->siocnt.b[1] << 8) | value); break;
        case 0x04000129: gba_serial_write_siocnt(serial,(value << 8) | serial->siocnt.b[0]); break;

        case 0x0400012A:
        case 0x0400012B:
            if(serial->mode == gba_serial_uart_mode){

                if(serial->siocnt.v & siocnt_fifo_enabled_flag){

                    gba_serial_fifo_push(&serial->send_fifo,value);

                    if(!(serial->siocnt.v & siocnt_send_fifo_full_flag) && serial->send_fifo.count >= gba_serial_fifo_capacity){
                        
                        serial->siocnt.v |= siocnt_send_fifo_full_flag;
                        
                        if(serial->siocnt.v & siocnt_irq_enabled_flag){
                            gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
                        }
                    }
                }
                else{
                    serial->uart_send_data = value;
                }
            }
            else{
                serial->data[4].b[address & 1] = value;
            }
            break;
    }
}

uint8_t gba_serial_read_register1_raw(gba_serial_t* serial,uint32_t address){
    uint8_t value = serial->gba->memory.bus.b[address & 0x03];

    switch(address){
        case 0x04000120: value = serial->data[0].b[0]; break;
        case 0x04000121: value = serial->data[0].b[1]; break;

        case 0x04000122: value = serial->data[1].b[0]; break;
        case 0x04000123: value = serial->data[1].b[1]; break;

        case 0x04000124: value = serial->data[2].b[0]; break;
        case 0x04000125: value = serial->data[2].b[1]; break;

        case 0x04000126: value = serial->data[3].b[0]; break;
        case 0x04000127: value = serial->data[3].b[1]; break;

        case 0x04000128: value = gba_serial_read_siocnt_lsb(serial); break;
        case 0x04000129: value = gba_serial_read_siocnt_msb(serial); break;

        case 0x0400012A:
        case 0x0400012B:
            if(serial->mode == gba_serial_uart_mode){

                if((serial->siocnt.v & siocnt_fifo_enabled_flag)){

                    value = gba_serial_fifo_pop(&serial->receive_fifo);

                    if(!(serial->siocnt.v & siocnt_receive_fifo_empty_flag) && !serial->receive_fifo.count){

                        serial->siocnt.v |= siocnt_receive_fifo_empty_flag;

                        if(serial->siocnt.v & siocnt_irq_enabled_flag){
                            gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
                        }
                    }
                }
                else{
                    value = serial->uart_receive_data;
                }
            }
            else{
                value = serial->data[4].b[address & 1];
            }
            break;
    }

    return value;
}


void gba_serial_write_register2_raw(gba_serial_t* serial,uint8_t value,uint32_t address){
    switch(address){
        // Selection Mode
        case 0x04000134: gba_serial_write_rcnt(serial,(serial->rcnt.b[1] << 8) | value); break;
        case 0x04000135: gba_serial_write_rcnt(serial,(value << 8) | serial->rcnt.b[0]); break;
        // Infrared
        case 0x04000136: break;
        case 0x04000137: break;

        // JOY Bus Control
        case 0x04000140: serial->joy_bus_control = (value & 0x40) | (serial->joy_bus_control & ~(value & 0x07)); break;
        case 0x04000141: break;
        case 0x04000142: break;
        case 0x04000143: break;

        // JOY Receive Data
        case 0x04000150: case 0x04000151: case 0x04000152: case 0x04000153:
            break;

        // JOY Send Data
        case 0x04000154: case 0x04000155: case 0x04000156: case 0x04000157:
            serial->joy_send_data.b[address & 0x03] = value;
            serial->joy_status |= 0x02;
            break;

        // JOY Status
        case 0x04000158: serial->joy_status = (serial->joy_status & ~0x30) | (value & 0x30); break;
        case 0x04000159: break;
        case 0x0400015A: break;
        case 0x0400015B: break;
    }
}

uint8_t gba_serial_read_register2_raw(gba_serial_t* serial,uint32_t address){
    uint8_t value = serial->gba->memory.bus.b[address & 0x03];

    switch(address){
        // Selection Mode
        case 0x04000134: value = gba_serial_read_rcnt_lsb(serial); break;
        case 0x04000135: value = gba_serial_read_rcnt_msb(serial); break;
        // Infrared
        case 0x04000136: value = 0x00; break;
        case 0x04000137: value = 0x00; break;

        // JOY Bus Control
        case 0x04000140: value = serial->joy_bus_control & 0x47; break;
        case 0x04000141: value = 0x00; break;
        case 0x04000142: value = 0x00; break;
        case 0x04000143: value = 0x00; break;

        // JOY Receive Data
        case 0x04000150: case 0x04000151: case 0x04000152: case 0x04000153:
            value = serial->joy_receive_data.b[address & 0x03];
            serial->joy_status &= ~0x08;
            break;

        // JOY Send Data
        case 0x04000154: case 0x04000155: case 0x04000156: case 0x04000157:
            value = 0x00;
            break;

        // JOY Status
        case 0x04000158: value = serial->joy_status & 0x3A; break;
        case 0x04000159: value = 0x00; break;
        case 0x0400015A: value = 0x00; break;
        case 0x0400015B: value = 0x00; break;
    }

    return value;
}


void gba_serial_reset(gba_serial_t* serial){

    memset(serial->data,0x00,sizeof(serial->data));
    
    serial->siocnt.v = 0x00;
    serial->rcnt.v = 0x00;

    serial->joy_bus_control = 0x00;
    serial->joy_receive_data.v = 0x00;
    serial->joy_send_data.v = 0x00;
    serial->joy_status = 0x00;

    serial->uart_send_data = 0x00;
    serial->uart_receive_data = 0x00;

    gba_serial_fifo_clear(&serial->send_fifo);
    gba_serial_fifo_clear(&serial->receive_fifo);

    serial->bits_received = 0;
    serial->start_cycle = 0;

    gba_serial_update_mode(serial,0x0000);
}