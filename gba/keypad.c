#include "keypad.h"
#include "gba.h"

const char* gba_keypad_button_names[gba_button_count] = {
    "A",
    "B",
    "Select",
    "Start",
    "Right",
    "Left",
    "Up",
    "Down",
    "R",
    "L"
};


void gba_keypad_init(gba_keypad_t* keypad,gba_t* gba){
    keypad->gba = gba;

    keypad->register_descriptor = (gba_io_descriptor_t){
        .write_byte = gba_keypad_write_register_byte,
        .read_byte = gba_keypad_read_register_byte,

        .write_halfword = gba_keypad_write_register_halfword,
        .read_halfword = gba_keypad_read_register_halfword,

        .write_word = gba_keypad_write_register_word,
        .read_word = gba_keypad_read_register_word,

        .data = keypad
    };
}


void gba_keypad_set_callback(gba_t* gba,gba_keypad_callback_t callback,void* data){
    gba->keypad.callback = callback;
    gba->keypad.callback_data = data;
}

void gba_keypad_remove_callback(gba_t* gba){
    gba->keypad.callback = NULL;
    gba->keypad.callback_data = NULL;
}


void gba_keypad_update_status(gba_keypad_t* keypad){

    if(!keypad->callback) return;

    memset(keypad->status,0x00,sizeof(keypad->status));
    
    keypad->callback(keypad->callback_data,keypad->status);

    gba_keypad_update_irq_line(keypad);
}

void gba_keypad_update_irq_line(gba_keypad_t* keypad){

    bool new_irq_line = false;

    if(keypad->irq_enabled){
        // Logical AND
        if(keypad->irq_condition){
            new_irq_line = true;
            for(int i = 0; i < gba_button_count; ++i){
                if(keypad->select[i] && !keypad->status[i]){
                    new_irq_line = false;
                    break;
                }
            }
        }
        // Logical OR
        else{
            for(int i = 0; i < gba_button_count; ++i){
                if(keypad->select[i] && keypad->status[i]){
                    new_irq_line = true;
                    break;
                }
            }
        }
    }

    if(!keypad->irq_line && new_irq_line){
        gba_interrupt_request(keypad->gba,gba_interrupt_keypad_flag,0);
    }

    keypad->irq_line = new_irq_line;
}


static inline uint8_t gba_keypad_read_status_lsb(gba_keypad_t* keypad){
    uint8_t* status = keypad->status;
    return (
        (status[gba_button_a] ? 0x00 : 0x01) |
        (status[gba_button_b] ? 0x00 : 0x02) |
        (status[gba_button_select] ? 0x00 : 0x04) |
        (status[gba_button_start] ? 0x00 : 0x08) |
        (status[gba_button_right] ? 0x00 : 0x10) |
        (status[gba_button_left] ? 0x00 : 0x20) |
        (status[gba_button_up] ? 0x00 : 0x40) |
        (status[gba_button_down] ? 0x00 : 0x80)
    );
}

static inline uint8_t gba_keypad_read_status_msb(gba_keypad_t* keypad){
    uint8_t* status = keypad->status;
    return (
        (status[gba_button_r] ? 0x00 : 0x01) |
        (status[gba_button_l] ? 0x00 : 0x02)
    );
}


static inline void gba_keypad_write_control_lsb(gba_keypad_t* keypad,uint8_t value){
    uint8_t* select = keypad->select;
    
    select[gba_button_a] = (value & 0x01) != 0x00;
    select[gba_button_b] = (value & 0x02) != 0x00;
    select[gba_button_select] = (value & 0x04) != 0x00;
    select[gba_button_start] = (value & 0x08) != 0x00;
    select[gba_button_right] = (value & 0x10) != 0x00;
    select[gba_button_left] = (value & 0x20) != 0x00;
    select[gba_button_up] = (value & 0x40) != 0x00;
    select[gba_button_down] = (value & 0x80) != 0x00;
}

static inline uint8_t gba_keypad_read_control_lsb(gba_keypad_t* keypad){
    uint8_t* select = keypad->select;
    return (
        (select[gba_button_a] ? 0x01 : 0x00) |
        (select[gba_button_b] ? 0x02 : 0x00) |
        (select[gba_button_select] ? 0x04 : 0x00) |
        (select[gba_button_start] ? 0x08 : 0x00) |
        (select[gba_button_right] ? 0x10 : 0x00) |
        (select[gba_button_left] ? 0x20 : 0x00) |
        (select[gba_button_up] ? 0x40 : 0x00) |
        (select[gba_button_down] ? 0x80 : 0x00)
    );
}

static inline void gba_keypad_write_control_msb(gba_keypad_t* keypad,uint8_t value){
    uint8_t* select = keypad->select;

    select[gba_button_r] = (value & 0x01) != 0x00;
    select[gba_button_l] = (value & 0x02) != 0x00;

    keypad->irq_enabled = (value & 0x40) != 0x00;
    keypad->irq_condition = (value & 0x80) != 0x00;
}

static inline uint8_t gba_keypad_read_control_msb(gba_keypad_t* keypad){
    uint8_t* select = keypad->select;
    return (
        (select[gba_button_r] ? 0x01 : 0x00) |
        (select[gba_button_l] ? 0x02 : 0x00) |
        (keypad->irq_enabled ? 0x40 : 0x00) |
        (keypad->irq_condition ? 0x80 : 0x00)
    );
}


void gba_keypad_write_register_byte(void* data,uint8_t value,uint16_t address){

    gba_keypad_t* keypad = (gba_keypad_t*)data;

    switch(address){
        // Keypad Status
        case 0x0130:
        case 0x0131:
            break;
        // Keypad Control
        case 0x0132:
            gba_keypad_write_control_lsb(keypad,value);
            gba_keypad_update_irq_line(keypad);
            break;
        case 0x0133:
            gba_keypad_write_control_msb(keypad,value);
            gba_keypad_update_irq_line(keypad);
            break;
    }
}

uint8_t gba_keypad_read_register_byte(void* data,uint16_t address){

    gba_keypad_t* keypad = (gba_keypad_t*)data;

    uint8_t value = gba_memory_bus_byte(&keypad->gba->memory,address);

    switch(address){
        // Keypad Status
        case 0x0130:
            value = gba_keypad_read_status_lsb(keypad);
            break;
        case 0x0131:
            value = gba_keypad_read_status_msb(keypad);
            break;
        // Keypad Control
        case 0x0132:
            value = gba_keypad_read_control_lsb(keypad);
            break;
        case 0x0133:
            value = gba_keypad_read_control_msb(keypad);
            break;
    }

    return value;
}


void gba_keypad_write_register_halfword(void* data,uint16_t value,uint16_t address){
    gba_keypad_t* keypad = (gba_keypad_t*)data;

    switch(address){
        // Keypad Status
        case 0x0130:
            break;
        // Keypad Control
        case 0x0132:
            gba_keypad_write_control_lsb(keypad,(value >> 0x00) & 0xFF);
            gba_keypad_write_control_msb(keypad,(value >> 0x08) & 0xFF);
            gba_keypad_update_irq_line(keypad);
            break;
    }
}

uint16_t gba_keypad_read_register_halfword(void* data,uint16_t address){
    gba_keypad_t* keypad = (gba_keypad_t*)data;

    uint16_t value = gba_memory_bus_halfword(&keypad->gba->memory,address);

    switch(address){
        // Keypad Status
        case 0x0130:
            value = (
                (gba_keypad_read_status_lsb(keypad) << 0x00) |
                (gba_keypad_read_status_msb(keypad) << 0x08)
            );
            break;
        // Keypad Control
        case 0x0132:
            value = (
                (gba_keypad_read_control_lsb(keypad) << 0x00) |
                (gba_keypad_read_control_msb(keypad) << 0x08)
            );
            break;
    }

    return value;
}


void gba_keypad_write_register_word(void* data,uint32_t value,uint16_t address){
    gba_keypad_t* keypad = (gba_keypad_t*)data;

    if(address == 0x0130){
        gba_keypad_write_control_lsb(keypad,(value >> 0x10) & 0xFF);
        gba_keypad_write_control_msb(keypad,(value >> 0x18) & 0xFF);

        gba_keypad_update_irq_line(keypad);
    }
}

uint32_t gba_keypad_read_register_word(void* data,uint16_t address){
    gba_keypad_t* keypad = (gba_keypad_t*)data;

    uint32_t value = gba_memory_bus_word(&keypad->gba->memory);

    if(address == 0x0130){
        value = (
            (gba_keypad_read_status_lsb(keypad) << 0x00) |
            (gba_keypad_read_status_msb(keypad) << 0x08) |
            (gba_keypad_read_control_lsb(keypad) << 0x10) |
            (gba_keypad_read_control_msb(keypad) << 0x18)
        );
    }

    return value;
}



void gba_keypad_reset(gba_keypad_t* keypad){
    memset(keypad->status,0x00,sizeof(keypad->status));
    memset(keypad->select,0x00,sizeof(keypad->select));
    keypad->irq_enabled = false;
    keypad->irq_condition = false;
    keypad->irq_line = false;
}