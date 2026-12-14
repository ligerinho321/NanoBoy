#include "eeprom.h"

typedef enum gba_eeprom_state_t {
    gba_eeprom_idle_state,
    gba_eeprom_command_state,
    gba_eeprom_prepare_for_read_state,
    gba_eeprom_read_unused_bits_state,
    gba_eeprom_read_state,
    gba_eeprom_prepare_for_write_state,
    gba_eeprom_write_state,
    gba_eeprom_invalid_state,
} gba_eeprom_state_t;


void gba_eeprom_init(gba_eeprom_t* eeprom,const char* path){
    uint8_t* data = NULL;
    size_t len = 0;

    if(!load_file(path,(void**)&data,&len)) return;

    if(len == 0x200){
        eeprom->data = data;
        eeprom->length = 0x200;
        eeprom->address_length = 0x06;
        eeprom->address_mask = 0x3F;
    }
    else if(len == 0x2000){
        eeprom->data = data;
        eeprom->length = 0x2000;
        eeprom->address_length = 0x0E;
        eeprom->address_mask = 0x3FF;
    }
    else{
        free(data);
    }
}

static bool gba_eeprom_init_from_length(gba_eeprom_t* eeprom,uint32_t length){

    if(length == 0x200){
        eeprom->data = (uint8_t*)malloc(0x200);

        if(eeprom->data == NULL){
            emu_printf_errno(malloc);
            return false;
        }
        
        memset(eeprom->data,0xFF,0x200);

        eeprom->length = 0x200;
        eeprom->address_length = 0x06;
        eeprom->address_mask = 0x3F;
    }
    else if(length == 0x2000){
        eeprom->data = (uint8_t*)malloc(0x2000);

        if(eeprom->data == NULL){
            emu_printf_errno(malloc);
            return false;
        }

        memset(eeprom->data,0xFF,0x2000);
        
        eeprom->length = 0x2000;
        eeprom->address_length = 0x0E;
        eeprom->address_mask = 0x3FF;
    }

    return true;
}

void gba_eeprom_uninit(gba_eeprom_t* eeprom){
    if(eeprom->data != NULL){
        free(eeprom->data);
        eeprom->data = NULL;
    }
    eeprom->length = 0x00;
    eeprom->address_length = 0x00;
    eeprom->address_mask = 0x00;
}


void gba_eeprom_write(gba_eeprom_t* eeprom,bool bit){

    switch(eeprom->state){
        case gba_eeprom_idle_state:{
            if(bit){
                eeprom->state = gba_eeprom_command_state;
            }
            break;
        }
        case gba_eeprom_command_state:{
            eeprom->state = bit ? gba_eeprom_prepare_for_read_state : gba_eeprom_prepare_for_write_state;
            eeprom->bit_count = 0x00;
            break;
        }
        case gba_eeprom_prepare_for_read_state:{
            if(eeprom->address_length && eeprom->bit_count == eeprom->address_length){
                eeprom->address &= eeprom->address_mask;
                eeprom->state = gba_eeprom_read_unused_bits_state;
                eeprom->bit_count = 0x00;
            }
            else if(eeprom->bit_count < 0x0F){
                eeprom->address = (eeprom->address << 0x01) | bit;
                ++eeprom->bit_count;
            }
            else{
                eeprom->state = gba_eeprom_invalid_state;
                printf("EEPROM size not identified\n");
            }
            break;
        }
        case gba_eeprom_prepare_for_write_state:{
            if(eeprom->address_length == 0x00) break;

            eeprom->address = (eeprom->address << 0x01) | bit;

            if(++eeprom->bit_count == eeprom->address_length){
                eeprom->address &= eeprom->address_mask;
                eeprom->state = gba_eeprom_write_state;
                eeprom->bit_count = 0x00;
            }
            break;
        }
        case gba_eeprom_write_state:{
            if(eeprom->bit_count < 0x40){
                eeprom->write_data = (eeprom->write_data << 0x01) | bit;
                ++eeprom->bit_count;
            }
            else{
                for(uint8_t i = 0; i < 8; ++i){
                    
                    uint8_t byte = (eeprom->write_data >> (56 - 8 * i)) & 0xFF;

                    eeprom->data[(eeprom->address << 0x03) | i] = byte;
                }
                eeprom->state = gba_eeprom_idle_state;
            }
            break;
        }
    }
}

bool gba_eeprom_read(gba_eeprom_t* eeprom){

    bool bit = 0x01;

    switch(eeprom->state){
        case gba_eeprom_prepare_for_read_state:{
            // Auto Detect
            if(eeprom->address_length == 0x00 && (eeprom->bit_count == 0x07 || eeprom->bit_count == 0x0F)){

                if(gba_eeprom_init_from_length(eeprom,(eeprom->bit_count == 0x07) ? 0x200 : 0x2000)){

                    eeprom->address = (eeprom->address >> 0x01) & eeprom->address_mask;

                    eeprom->state = gba_eeprom_read_unused_bits_state;
                    eeprom->bit_count = 0x00;
                }
                else{
                    eeprom->state = gba_eeprom_invalid_state;
                    break;
                }
            }
            else{
                break;
            }
            /* fallthrough */
        }
        case gba_eeprom_read_unused_bits_state:{
            if(++eeprom->bit_count >= 0x04){
                eeprom->state = gba_eeprom_read_state;
                eeprom->bit_count = 0x00;
            }
            break;
        }
        case gba_eeprom_read_state:{
            uint8_t byte = eeprom->data[(eeprom->address << 0x03) | (eeprom->bit_count >> 0x03)];

            bit = (byte >> (0x07 - (eeprom->bit_count & 0x07))) & 0x01;

            if(++eeprom->bit_count >= 0x40){
                eeprom->state = gba_eeprom_idle_state;
            }
            break;
        }
    }

    return bit;
}


void gba_eeprom_reset(gba_eeprom_t* eeprom){
    eeprom->state = gba_eeprom_idle_state;
    eeprom->address = 0x00;
    eeprom->bit_count = 0x00;
    eeprom->write_data = 0x00;
}