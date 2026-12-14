#include "flash.h"

typedef enum _gba_flash_mode_state_t {
    gba_flash_wait_mode_state,
    gba_flash_erase_mode_state,
    gba_flash_write_mode_state,
    gba_flash_select_bank_mode_state,
} gba_flash_mode_state_t;

typedef enum _gba_flash_command_t {
    gba_flash_enter_id_mode_command = 0x90,
    gba_flash_exit_id_mode_command = 0xF0,
    gba_flash_erase_command = 0x80,
    gba_flash_erase_all_command = 0x10,
    gba_flash_erase_sector_command = 0x30,
    gba_flash_write_command = 0xA0,
    gba_flash_select_bank_command = 0xB0,
} gba_flash_command_t;


void gba_flash_init(gba_flash_t* flash,uint32_t length,uint16_t id){

    flash->data = (uint8_t*)malloc(length);
    
    if(flash->data != NULL){

        // Segundo a ROM de teste flash64.gba/flash128.gba a 
        // memoria não inicializada está preenchida com 0xFF
        memset(flash->data,0xFF,length);

        flash->length = length;
    }
    else{
        emu_printf_errno(malloc);
    }

    flash->id = id;
}

void gba_flash_uninit(gba_flash_t* flash){

    if(flash->data != NULL){
        free(flash->data);
        flash->data = NULL;
    }

    flash->length = 0;

    flash->id = 0x0000;
}


void gba_flash_write(gba_flash_t* flash,uint8_t value,uint32_t address){
    address &= 0xFFFF;

    switch(flash->mode_state){
        case gba_flash_wait_mode_state:{
            switch(flash->command_state){
                case 0:
                    if(address == 0x5555 && value == 0xAA){
                        flash->command_state = 1;
                    }
                    break;
                case 1:
                    if(address == 0x2AAA && value == 0x55){
                        flash->command_state = 2;
                    }
                    else{
                        flash->command_state = 0;
                    }
                    break;
                case 2:
                    if(address == 0x5555){
                        switch(value){
                            case gba_flash_enter_id_mode_command:
                                flash->id_mode = true;
                                break;
                            case gba_flash_exit_id_mode_command:
                                flash->id_mode = false;
                                break;
                            case gba_flash_erase_command:
                                flash->mode_state = gba_flash_erase_mode_state;
                                break;
                            case gba_flash_write_command:
                                flash->mode_state = gba_flash_write_mode_state;
                                break;
                            case gba_flash_select_bank_command:
                                flash->mode_state = gba_flash_select_bank_mode_state;
                                break;
                        }
                    }

                    flash->command_state = 0;
                    break;
            }
            break;
        }
        case gba_flash_erase_mode_state:{
            switch(flash->command_state){
                case 0:
                    if(address == 0x5555 && value == 0xAA){
                        flash->command_state = 1;
                    }
                    else{
                        flash->mode_state = gba_flash_wait_mode_state;
                        flash->command_state = 0;
                    }
                    break;
                case 1:
                    if(address == 0x2AAA && value == 0x55){
                        flash->command_state = 2;
                    }
                    else{
                        flash->mode_state = gba_flash_wait_mode_state;
                        flash->command_state = 0;
                    }
                    break;
                case 2:
                    if(address == 0x5555 && value == gba_flash_erase_all_command){
                        memset(flash->data,0xFF,flash->length);
                    }
                    else if(value == gba_flash_erase_sector_command){
                        memset(flash->bank_ptr + (address & 0xF000),0xFF,0x1000);
                    }

                    flash->mode_state = gba_flash_wait_mode_state;
                    flash->command_state = 0;
                    break;
            }
            break;
        }
        case gba_flash_write_mode_state:{
            flash->bank_ptr[address & 0xFFFF] &= value;

            flash->mode_state = gba_flash_wait_mode_state;
            flash->command_state = 0;
            break;
        }
        case gba_flash_select_bank_mode_state:{
            if(address == 0x0000 && flash->length > 0x10000){
                flash->select_bank = value & 0x01;
                flash->bank_ptr = flash->data + (flash->select_bank << 0x10);
            }

            flash->mode_state = gba_flash_wait_mode_state;
            flash->command_state = 0;
            break;
        }
    }
}

uint8_t gba_flash_read(gba_flash_t* flash,uint32_t address){
    if(flash->id_mode){
        return ((address & 0x01) ? (flash->id >> 0x08) : (flash->id >> 0x00)) & 0xFF;
    }
    return flash->bank_ptr[address & 0xFFFF];
}


void gba_flash_reset(gba_flash_t* flash){
    flash->id_mode = false;

    flash->select_bank = 0x00;
    flash->bank_ptr = flash->data;

    flash->mode_state = gba_flash_wait_mode_state;
    flash->command_state = 0;
}