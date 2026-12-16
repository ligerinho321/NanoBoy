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

    serial->register_descriptor = (gba_io_descriptor_t){
        .write_byte = gba_serial_write_register_byte,
        .read_byte = gba_serial_read_register_byte,

        .write_halfword = gba_serial_write_register_halfword,
        .read_halfword = gba_serial_read_register_halfword,

        .write_word = gba_serial_write_register_word,
        .read_word = gba_serial_read_register_word,

        .data = serial
    };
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


void gba_serial_transfer(gba_t* gba){

    gba_serial_t* serial = &gba->serial;

    if(serial->mode != gba_serial_normal8_mode && serial->mode != gba_serial_normal32_mode) return;

    if(!(serial->siocnt & siocnt_start_flag) || !(serial->siocnt & siocnt_shift_clock_flag)) return;

    if(serial->start_cycle >= gba->cycle) return;

    // 16MHZ / 256KHZ -> 64 cycles per bit
    // 16MHZ / 2MHZ   ->  8 cycles per bit

    uint8_t shift = (serial->siocnt & siocnt_internal_shift_clock_flag) ? 3 : 6;

    uint8_t length = (serial->siocnt & siocnt_normal_data_length_flag) ? 32 : 8;

    uint64_t cycles = gba->cycle - serial->start_cycle;

    uint32_t steps = cycles >> shift;

    if(length == 32){
        uint32_t value = ((uint32_t)serial->data[1] << 0x10) | serial->data[0];

        for(uint32_t i = 0; i < steps; ++i){

            bool send_bit = (value & 0x80000000) != 0;
            bool receive_bit = (serial->rcnt & rcnt_si_flag) != 0;

            value = (value << 1) | receive_bit;

            if(send_bit){
                serial->rcnt |= rcnt_so_flag;
            }
            else{
                serial->rcnt &= ~rcnt_so_flag;
            }
        }

        serial->data[0] = (value >> 0x00) & 0xFFFF;
        serial->data[1] = (value >> 0x10) & 0xFFFF;
    }
    else{
        uint8_t value = serial->data[4] & 0xFF;

        for(uint32_t i = 0; i < steps; ++i){
            
            bool send_bit = (value & 0x80) != 0;
            bool receive_bit = (serial->rcnt & rcnt_si_flag) != 0;

            value = (value << 1) | receive_bit;
            
            if(send_bit){
                serial->rcnt |= rcnt_so_flag;
            }
            else{
                serial->rcnt &= ~rcnt_so_flag;
            }
        }

        serial->data[4] = (serial->data[4] & 0xFF00) | value;
    }


    serial->bits_received += steps;

    if(serial->bits_received >= length){
        
        serial->siocnt &= ~siocnt_start_flag;

        if(serial->siocnt & siocnt_so_flag){
            serial->rcnt |= rcnt_so_flag;
        }
        else{
            serial->rcnt &= ~rcnt_so_flag;
        }

        if(serial->siocnt & siocnt_irq_enabled_flag){
            gba_interrupt_request(gba,gba_interrupt_serial_flag,0);
        }

        gba_schedule_remove(gba,gba_event_serial_transfer);
    }
    else{
        serial->start_cycle += (uint64_t)steps << shift;
    }
}


static void gba_serial_update_mode(gba_serial_t* serial,uint8_t bits){
    if(bits & 8){
        if(bits & 4){
            serial->mode = gba_serial_joy_bus_mode;

            serial->rcnt &= ~(rcnt_sd_flag | rcnt_sc_flag);
            serial->rcnt |= (rcnt_so_flag | rcnt_si_flag);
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

                serial->siocnt |= siocnt_si_flag;

                // Does changing the mode clear the start bit?
                serial->siocnt &= ~siocnt_start_flag;

                serial->rcnt &= ~rcnt_sd_flag;
                serial->rcnt |= (rcnt_so_flag | rcnt_si_flag | rcnt_sc_flag);
                break;
            }
            case 0x02:
            {
                serial->mode = gba_serial_multiplayer_mode;

                serial->siocnt |= siocnt_sd_terminal_flag | siocnt_si_terminal_flag;

                // Does changing the mode clear the start bit?
                serial->siocnt &= ~siocnt_start_flag;

                serial->siocnt &= ~(siocnt_multiplayer_error_flag | siocnt_multiplayer_id_flag);

                // In Multiplayer mode, when nothing is connected, the pins remain at a high level.
                serial->rcnt |= (rcnt_so_flag | rcnt_si_flag | rcnt_sd_flag | rcnt_sc_flag);
                break;
            }
            case 0x03:
            {
                serial->mode = gba_serial_uart_mode;
                
                serial->siocnt &= ~(siocnt_error_flag | siocnt_receive_fifo_empty_flag | siocnt_send_fifo_full_flag);

                serial->siocnt |= (
                    ((serial->send_fifo.count >= gba_serial_fifo_capacity) ? siocnt_send_fifo_full_flag : 0x00) |
                    ((!serial->receive_fifo.count) ? siocnt_receive_fifo_empty_flag : 0x00)
                );

                // In UART mode, when nothing is connected, the pins remain at a high level.
                serial->rcnt |= (rcnt_so_flag | rcnt_si_flag | rcnt_sd_flag | rcnt_sc_flag);
                break;
            }
        }
    }

    // Are the data registers reset when the mode changes?
    memset(serial->data,0,sizeof(serial->data));

    gba_schedule_remove(serial->gba,gba_event_serial_transfer);
}


static void gba_serial_write_siocnt(gba_serial_t* serial,uint16_t value){

    if((value & siocnt_mode_flag) != (serial->rcnt & siocnt_mode_flag)){
        uint8_t bits = ((serial->rcnt >> 12) & 12) | ((value >> 12) & 3);
        gba_serial_update_mode(serial,bits);
    }

    switch(serial->mode){
        case gba_serial_normal8_mode:
        case gba_serial_normal32_mode:{
            value &= 0x7F8B;

            bool old_start = serial->siocnt & siocnt_start_flag;
            bool new_start = value & siocnt_start_flag;

            if(!new_start){
                if(value & siocnt_so_flag){
                    serial->rcnt |= rcnt_so_flag;
                }
                else{
                    serial->rcnt &= ~rcnt_so_flag;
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

            serial->siocnt = (serial->siocnt & ~0x7F8B) | value;
            break;
        }
        case gba_serial_multiplayer_mode:{
            value &= 0x7F83;

            bool old_start = serial->siocnt & siocnt_start_flag;
            bool new_start = value & siocnt_start_flag;

            if(old_start != new_start){
                if(new_start){
                    serial->data[0] = 0xFFFF;
                    serial->data[1] = 0xFFFF;
                    serial->data[2] = 0xFFFF;
                    serial->data[3] = 0xFFFF;
                }
                else{

                }
            }

            serial->siocnt = (serial->siocnt & ~0x7F83) | value;
            break;
        }
        case gba_serial_uart_mode:{
            value &= 0x7F8F;

            if((serial->siocnt & siocnt_fifo_enabled_flag) && !(value & siocnt_fifo_enabled_flag)){
                
                serial->siocnt &= ~siocnt_send_fifo_full_flag;

                if(!(serial->siocnt & siocnt_receive_fifo_empty_flag)){

                    serial->siocnt |= siocnt_receive_fifo_empty_flag;

                    if(serial->siocnt & siocnt_irq_enabled_flag){
                        gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
                    }
                }

                gba_serial_fifo_clear(&serial->send_fifo);
                gba_serial_fifo_clear(&serial->receive_fifo);
            }

            serial->siocnt = (serial->siocnt & ~0x7F8F) | value;
            break;
        }
        case gba_serial_gp_mode:
        case gba_serial_joy_bus_mode:{
            value &= 0x7F8F;

            serial->siocnt = value;
            break;
        }
    }
}


static void gba_serial_write_rcnt(gba_serial_t* serial,uint16_t value){
    
    if((value & rcnt_mode_flag) != (serial->rcnt & rcnt_mode_flag)){
        uint8_t bits = ((value >> 12) & 12) | ((serial->siocnt >> 12) & 3);
        gba_serial_update_mode(serial,bits);
    }

    if(serial->mode == gba_serial_gp_mode){
        uint8_t mask = (value >> 0x04) & 0x0F;
        
        serial->rcnt = (value & mask) | (serial->rcnt & ~mask);
    }

    serial->rcnt = (value & 0xC1F0) | (serial->rcnt & 0x0F);
}

static inline uint8_t gba_serial_read_rcnt_lsb(gba_serial_t* serial){
    if(serial->mode == gba_serial_gp_mode){
        uint8_t mask = (serial->rcnt >> 0x04) & 0x0F;
        return (serial->rcnt & 0xF0) | (serial->rcnt & mask) | (0x0F & ~mask);
    }
    else{
        return (serial->rcnt >> 0x00) & 0xFF;
    }
}

static inline uint8_t gba_serial_read_rcnt_msb(gba_serial_t* serial){
    return (serial->rcnt >> 0x08) & 0xFF;
}


static void gba_serial_write_uart_siodata(gba_serial_t* serial,uint8_t value){
    if(serial->siocnt & siocnt_fifo_enabled_flag){

        gba_serial_fifo_push(&serial->send_fifo,value);

        if(!(serial->siocnt & siocnt_send_fifo_full_flag) && serial->send_fifo.count >= gba_serial_fifo_capacity){
            
            serial->siocnt |= siocnt_send_fifo_full_flag;
            
            if(serial->siocnt & siocnt_irq_enabled_flag){
                gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
            }
        }
    }
    else{
        serial->uart_send_data = value;
    }
}

static uint8_t gba_serial_read_uart_siodata(gba_serial_t* serial){
    uint8_t value = 0x00;

    if((serial->siocnt & siocnt_fifo_enabled_flag)){

        value = gba_serial_fifo_pop(&serial->receive_fifo);

        if(!(serial->siocnt & siocnt_receive_fifo_empty_flag) && !serial->receive_fifo.count){

            serial->siocnt |= siocnt_receive_fifo_empty_flag;

            if(serial->siocnt & siocnt_irq_enabled_flag){
                gba_interrupt_request(serial->gba,gba_interrupt_serial_flag,0);
            }
        }
    }
    else{
        value = serial->uart_receive_data;
    }

    return value;
}


void gba_serial_write_register_byte(void* data,uint8_t value,uint16_t address){
    gba_serial_t* serial = (gba_serial_t*)data;

    switch(address){
        case 0x0120:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[0] = (serial->data[0] & 0xFF00) | value;
            }
            break;
        case 0x0121:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[0] = (value << 0x08) | (serial->data[0] & 0xFF);
            }
            break;
        case 0x0122:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[1] = (serial->data[1] & 0xFF00) | value;
            }
            break;
        case 0x0123:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[1] = (value << 0x08) | (serial->data[1] & 0xFF);
            }
            break;

        case 0x0124: break;
        case 0x0125: break;

        case 0x0126: break;
        case 0x0127: break;

        case 0x0128:
            gba_serial_write_siocnt(serial,(serial->siocnt & 0xFF00) | value);
            break;
        case 0x0129:
            gba_serial_write_siocnt(serial,(value << 0x08) | (serial->siocnt & 0xFF));
            break;

        case 0x012A:
            if(serial->mode == gba_serial_uart_mode){
                gba_serial_write_uart_siodata(serial,value);
            }
            else{
                serial->data[4] = (serial->data[4] & 0xFF00) | value;
            }
            break;
        case 0x012B:
            if(serial->mode != gba_serial_uart_mode){
                serial->data[4] = (value << 0x08) | (serial->data[4] & 0xFF);
            }
            break;

        // Selection Mode
        case 0x0134:
            gba_serial_write_rcnt(serial,(serial->rcnt & 0xFF00) | value);
            break;
        case 0x0135:
            gba_serial_write_rcnt(serial,(value << 0x08) | (serial->rcnt & 0xFF));
            break;
        // Infrared
        case 0x0136: break;
        case 0x0137: break;

        // JOY Bus Control
        case 0x0140:
            serial->joy_bus_control = (value & 0x40) | ((serial->joy_bus_control & 0x07) & ~value);
            break;
        case 0x0141: break;
        case 0x0142: break;
        case 0x0143: break;

        // JOY Receive Data
        case 0x0150: case 0x0151: case 0x0152: case 0x0153:
            break;

        // JOY Send Data
        case 0x0154: case 0x0155: case 0x0156: case 0x0157:{
            uint8_t shift = (address & 0x03) << 0x03;
            serial->joy_send_data = (serial->joy_send_data & ~(0xFFu << shift)) | ((uint32_t)value << shift);
            serial->joy_status |= 0x02;
            break;
        }

        // JOY Status
        case 0x0158: serial->joy_status = (serial->joy_status & ~0x30) | (value & 0x30); break;
        case 0x0159: break;
        case 0x015A: break;
        case 0x015B: break;
    }
}

uint8_t gba_serial_read_register_byte(void* data,uint16_t address){
    gba_serial_t* serial = (gba_serial_t*)data;

    uint8_t value = gba_memory_bus_byte(&serial->gba->memory,address);

    switch(address){
        case 0x0120: value = (serial->data[0] >> 0x00) & 0xFF; break;
        case 0x0121: value = (serial->data[0] >> 0x08) & 0xFF; break;

        case 0x0122: value = (serial->data[1] >> 0x00) & 0xFF; break;
        case 0x0123: value = (serial->data[1] >> 0x08) & 0xFF; break;

        case 0x0124: value = (serial->data[2] >> 0x00) & 0xFF; break;
        case 0x0125: value = (serial->data[2] >> 0x08) & 0xFF; break;

        case 0x0126: value = (serial->data[3] >> 0x00) & 0xFF; break;
        case 0x0127: value = (serial->data[3] >> 0x08) & 0xFF; break;

        case 0x0128:
            value = (serial->siocnt >> 0x00) & 0xFF;
            if(serial->mode == gba_serial_uart_mode){
                serial->siocnt &= ~siocnt_error_flag;
            }
            break;
        case 0x0129:
            value = (serial->siocnt >> 0x08) & 0xFF;
            if(serial->mode == gba_serial_uart_mode){
                serial->siocnt &= ~siocnt_error_flag;
            }
            break;

        case 0x012A:
            if(serial->mode == gba_serial_uart_mode){
                value = gba_serial_read_uart_siodata(serial);
            }
            else{
                value = (serial->data[4] >> 0x00) & 0xFF;
            }
            break;
        case 0x012B:
            if(serial->mode == gba_serial_uart_mode){
                value = 0x00;
            }
            else{
                value = (serial->data[4] >> 0x08) & 0xFF;
            }
            break;

        // Selection Mode
        case 0x0134: value = gba_serial_read_rcnt_lsb(serial); break;
        case 0x0135: value = gba_serial_read_rcnt_msb(serial); break;
        // Infrared
        case 0x0136: value = 0x00; break;
        case 0x0137: value = 0x00; break;

        // JOY Bus Control
        case 0x0140: value = serial->joy_bus_control & 0x47; break;
        case 0x0141: value = 0x00; break;
        case 0x0142: value = 0x00; break;
        case 0x0143: value = 0x00; break;

        // JOY Receive Data
        case 0x0150: case 0x0151: case 0x0152: case 0x0153:{
            uint8_t shift = (address & 0x03) << 0x03;
            value = (serial->joy_receive_data >> shift) & 0xFF;
            serial->joy_status &= ~0x08;
            break;
        }

        // JOY Send Data
        case 0x0154: case 0x0155: case 0x0156: case 0x0157:
            value = 0x00;
            break;

        // JOY Status
        case 0x0158: value = serial->joy_status & 0x3A; break;
        case 0x0159: value = 0x00; break;
        case 0x015A: value = 0x00; break;
        case 0x015B: value = 0x00; break;
    }

    return value;
}


void gba_serial_write_register_halfword(void* data,uint16_t value,uint16_t address){
    gba_serial_t* serial = (gba_serial_t*)data;

    switch(address){
        case 0x0120:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[0] = value;
            }
            break;
        case 0x0122:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[1] = value;
            }
            break;

        case 0x0124: break;
        case 0x0126: break;

        case 0x0128:
            gba_serial_write_siocnt(serial,value);
            break;

        case 0x012A:
            if(serial->mode == gba_serial_uart_mode){
                gba_serial_write_uart_siodata(serial,(value >> 0x00) & 0xFF);
            }
            else{
                serial->data[4] = value;
            }
            break;
    
        // Selection Mode
        case 0x0134:
            gba_serial_write_rcnt(serial,value);
            break;
        // Infrared
        case 0x0136: break;

        // JOY Bus Control
        case 0x0140:
            serial->joy_bus_control = (value & 0x40) | ((serial->joy_bus_control & 0x07) & ~value);
            break;
        case 0x0142: break;

        // JOY Receive Data
        case 0x0150:
        case 0x0152:
            break;

        // JOY Send Data
        case 0x0154:
            serial->joy_send_data = (serial->joy_send_data & 0xFFFF0000) | value;
            serial->joy_status |= 0x02;
            break;
        case 0x0156:
            serial->joy_send_data = ((uint32_t)value << 0x10) | (serial->joy_send_data & 0x0000FFFF);
            serial->joy_status |= 0x02;
            break;

        // JOY Status
        case 0x0158: serial->joy_status = (serial->joy_status & ~0x30) | (value & 0x30); break;
        case 0x015A: break;
    }
}

uint16_t gba_serial_read_register_halfword(void* data,uint16_t address){
    gba_serial_t* serial = (gba_serial_t*)data;

    uint16_t value = gba_memory_bus_halfword(&serial->gba->memory,address);

    switch(address){
        case 0x0120: value = serial->data[0]; break;

        case 0x0122: value = serial->data[1]; break;

        case 0x0124: value = serial->data[2]; break;

        case 0x0126: value = serial->data[3]; break;

        case 0x0128:
            value = serial->siocnt;
            if(serial->mode == gba_serial_uart_mode){
                serial->siocnt &= ~siocnt_error_flag;
            }
            break;

        case 0x012A:
            if(serial->mode == gba_serial_uart_mode){
                value = gba_serial_read_uart_siodata(serial);
            }
            else{
                value = serial->data[4];
            }
            break;

        // Selection Mode
        case 0x0134:
            value = (
                (gba_serial_read_rcnt_lsb(serial) << 0x00) |
                (gba_serial_read_rcnt_msb(serial) << 0x08)
            );
            break;
        // Infrared
        case 0x0136: value = 0x00; break;

        // JOY Bus Control
        case 0x0140: value = serial->joy_bus_control & 0x47; break;
        case 0x0142: value = 0x00; break;

        // JOY Receive Data
        case 0x0150:
            value = (serial->joy_receive_data >> 0x00) & 0xFFFF;
            serial->joy_status &= ~0x08;
            break;
        case 0x0152:
            value = (serial->joy_receive_data >> 0x10) & 0xFFFF;
            serial->joy_status &= ~0x08;
            break;

        // JOY Send Data
        case 0x0154:
        case 0x0156:
            value = 0x00;
            break;

        // JOY Status
        case 0x0158: value = serial->joy_status & 0x3A; break;
        case 0x015A: value = 0x00; break;
    }

    return value;
}


void gba_serial_write_register_word(void* data,uint32_t value,uint16_t address){
    gba_serial_t* serial = (gba_serial_t*)data;

    switch(address){
        case 0x0120:
            if(serial->mode == gba_serial_normal32_mode){
                serial->data[0] = (value >> 0x00) & 0xFFFF;
                serial->data[1] = (value >> 0x10) & 0xFFFF;
            }
            break;

        case 0x0124:
            break;

        case 0x0128:
            if(serial->mode == gba_serial_uart_mode){
                gba_serial_write_uart_siodata(serial,(value >> 0x10) & 0xFF);
            }
            else{
                serial->data[4] = (value >> 0x10) & 0xFFFF;
            }

            gba_serial_write_siocnt(serial,(value >> 0x00) & 0xFFFF);
            break;

        // Selection Mode / Infrared
        case 0x0134:
            gba_serial_write_rcnt(serial,(value >> 0x00) & 0xFFFF);
            break;

        // JOY Bus Control
        case 0x0140:
            serial->joy_bus_control = (value & 0x40) | ((serial->joy_bus_control & 0x07) & ~value); break;
            break;

        // JOY Receive Data
        case 0x0150:
            break;

        // JOY Send Data
        case 0x0154:
            serial->joy_send_data = value;
            serial->joy_status |= 0x02;
            break;

        // JOY Status
        case 0x0158:
            serial->joy_status = (serial->joy_status & ~0x30) | (value & 0x30);
            break;
    }
}

uint32_t gba_serial_read_register_word(void* data,uint16_t address){
    gba_serial_t* serial = (gba_serial_t*)data;

    uint32_t value = gba_memory_bus_word(&serial->gba->memory);

    switch(address){
        case 0x0120:
            value = ((uint32_t)serial->data[1] << 0x10) | serial->data[0];
            break;

        case 0x0124:
            value = ((uint32_t)serial->data[3] << 0x10) | serial->data[2];
            break;

        case 0x0128:
            value = serial->siocnt;

            if(serial->mode == gba_serial_uart_mode){
                serial->siocnt &= ~siocnt_error_flag;
            }

            if(serial->mode == gba_serial_uart_mode){
                value |= gba_serial_read_uart_siodata(serial) << 0x10;
            }
            else{
                value |= (uint32_t)serial->data[4] << 0x10;
            }
            break;

        // Selection Mode / Infrared
        case 0x0134:
            value = (
                (gba_serial_read_rcnt_lsb(serial) << 0x00) |
                (gba_serial_read_rcnt_msb(serial) << 0x08)
            );
            break;

        // JOY Bus Control
        case 0x0140:
            value = serial->joy_bus_control & 0x47;
            break;

        // JOY Receive Data
        case 0x0150:
            value = serial->joy_receive_data;
            serial->joy_status &= ~0x08;
            break;

        // JOY Send Data
        case 0x0154:
            value = 0x00;
            break;

        // JOY Status
        case 0x0158:
            value = serial->joy_status & 0x3A;
            break;
    }

    return value;
}


void gba_serial_reset(gba_serial_t* serial){

    memset(serial->data,0x00,sizeof(serial->data));
    
    serial->siocnt = 0x00;
    serial->rcnt = 0x00;

    serial->joy_bus_control = 0x00;
    serial->joy_receive_data = 0x00;
    serial->joy_send_data = 0x00;
    serial->joy_status = 0x00;

    serial->uart_send_data = 0x00;
    serial->uart_receive_data = 0x00;

    gba_serial_fifo_clear(&serial->send_fifo);
    gba_serial_fifo_clear(&serial->receive_fifo);

    serial->bits_received = 0;
    serial->start_cycle = 0;

    gba_serial_update_mode(serial,0x0000);
}