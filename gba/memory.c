#include "memory.h"
#include "gba.h"

void gba_memory_init(gba_memory_t* memory,gba_t* gba){
    memory->gba = gba;
}


void gba_memory_init_io(gba_memory_t* memory){

    gba_io_descriptor_t* ppu_register_descriptor = &memory->gba->ppu.register_descriptor;
    gba_io_descriptor_t* apu_register_descriptor = &memory->gba->apu.register_descriptor;
    gba_io_descriptor_t* dma_register_descriptor = &memory->gba->dma.register_descriptor;
    gba_io_descriptor_t* timer_register_descriptor = &memory->gba->timer.register_descriptor;
    gba_io_descriptor_t* serial_register_descriptor = &memory->gba->serial.register_descriptor;
    gba_io_descriptor_t* keypad_register_descriptor = &memory->gba->keypad.register_descriptor;
    gba_io_descriptor_t* others_register_descriptor = &memory->gba->register_descriptor;

    for(uint32_t i = 0x00; i < 0x60; ++i) memory->io[i] = ppu_register_descriptor;

    for(uint32_t i = 0x60; i < 0xB0; ++i) memory->io[i] = apu_register_descriptor;

    for(uint32_t i = 0xB0; i < 0x100; ++i) memory->io[i] = dma_register_descriptor;

    for(uint32_t i = 0x100; i < 0x120; ++i) memory->io[i] = timer_register_descriptor;

    for(uint32_t i = 0x120; i < 0x130; ++i) memory->io[i] = serial_register_descriptor;

    for(uint32_t i = 0x130; i < 0x134; ++i) memory->io[i] = keypad_register_descriptor;

    for(uint32_t i = 0x134; i < 0x200; ++i) memory->io[i] = serial_register_descriptor;

    for(uint32_t i = 0x200; i < 0x304; ++i) memory->io[i] = others_register_descriptor;
}


static inline void gba_memory_write_control_lsb(gba_memory_control_t* control,uint8_t value){
    control->wram_disabled = (value & 0x01) != 0x00;
    control->unknown0 = (value >> 0x01) & 0x03;
    control->cgb_bootrom_disabled = (value & 0x08) != 0x00;
    control->ewram_enabled = (value & 0x20) != 0x00;
}

static inline uint8_t gba_memory_read_control_lsb(gba_memory_control_t* control){
    return (
        (control->wram_disabled ? 0x01 : 0x00) |
        ((control->unknown0 & 0x03) << 0x01) |
        (control->cgb_bootrom_disabled ? 0x08 : 0x00) |
        (control->ewram_enabled ? 0x20 : 0x00)
    );
}

static inline void gba_memory_write_control_msb(gba_memory_control_t* control,uint8_t value){
    control->wram_waitstate = value & 0x0F;
    control->unknown1 = (value >> 0x04) & 0x0F;
}

static inline uint8_t gba_memory_read_control_msb(gba_memory_control_t* control){
    return (
        ((control->wram_waitstate & 0x0F) << 0x00) |
        ((control->unknown1 & 0x0F) << 0x04) 
    );
}



static inline void gba_memory_write_register_byte(gba_memory_t* memory,uint8_t value,uint32_t address){

    if(address < 0x04000304){
        address &= 0xFFFF;
        gba_io_descriptor_t* descriptor = memory->io[address];
        descriptor->write_byte(descriptor->data,value,address);
    }
    else{
        switch(address & 0xFFFF){
            case 0x0800: gba_memory_write_control_lsb(&memory->control,value); break;
            case 0x0801: break;
            case 0x0802: break;
            case 0x0803: gba_memory_write_control_msb(&memory->control,value); break;
        }
    }
}

static inline uint32_t gba_memory_read_register_byte(gba_memory_t* memory,uint32_t address){

    uint8_t value = 0x00;

    if(address < 0x04000304){
        address &= 0xFFFF;
        gba_io_descriptor_t* descriptor = memory->io[address];
        value = descriptor->read_byte(descriptor->data,address);
    }
    else{
        value = gba_memory_bus_byte(memory,address);

        switch(address & 0xFFFF){
            case 0x0800: value = gba_memory_read_control_lsb(&memory->control); break;
            case 0x0801: value = 0x00; break;
            case 0x0802: value = 0x00; break;
            case 0x0803: value = gba_memory_read_control_msb(&memory->control); break;
        }
    }

    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline void gba_memory_write_register_halfword(gba_memory_t* memory,uint16_t value,uint32_t address){

    if(address < 0x04000304){
        address &= 0xFFFE;
        gba_io_descriptor_t* descriptor = memory->io[address];
        descriptor->write_halfword(descriptor->data,value,address);
    }
    else{
        switch(address & 0xFFFE){
            case 0x0800: gba_memory_write_control_lsb(&memory->control,(value >> 0x00) & 0xFF); break;
            case 0x0802: gba_memory_write_control_msb(&memory->control,(value >> 0x08) & 0xFF); break;
        }
    }
}

static inline uint32_t gba_memory_read_register_halfword(gba_memory_t* memory,uint32_t address){
    uint16_t value = 0x00;

    if(address < 0x04000304){
        address &= 0xFFFE;
        gba_io_descriptor_t* descriptor = memory->io[address];
        value = descriptor->read_halfword(descriptor->data,address);
    }
    else{
        value = gba_memory_bus_halfword(memory,address);

        switch(address & 0xFFFE){
            case 0x0800:
                value = (gba_memory_read_control_lsb(&memory->control) << 0x00);
                break;
            case 0x0802:
                value = (gba_memory_read_control_msb(&memory->control) << 0x08);
                break;
        }
    }

    return (value << 0x10) | (value << 0x00);
}


static inline void gba_memory_write_register_word(gba_memory_t* memory,uint32_t value,uint32_t address){

    if(address < 0x04000304){
        address &= 0xFFFC;
        gba_io_descriptor_t* descriptor = memory->io[address];
        descriptor->write_word(descriptor->data,value,address);
    }
    else{
        if((address & 0xFFFC) == 0x0800){
            gba_memory_write_control_lsb(&memory->control,(value >> 0x00) & 0xFF);
            gba_memory_write_control_msb(&memory->control,(value >> 0x18) & 0xFF);
        }
    }
}

static inline uint32_t gba_memory_read_register_word(gba_memory_t* memory,uint32_t address){
    uint32_t value = 0x00;

    if(address < 0x04000304){
        address &= 0xFFFC;
        gba_io_descriptor_t* descriptor = memory->io[address];
        value = descriptor->read_word(descriptor->data,address);
    }
    else{
        value = gba_memory_bus_word(memory);

        if((address & 0xFFFC) == 0x0800){
            value = (
                (gba_memory_read_control_lsb(&memory->control) << 0x00) |
                (gba_memory_read_control_msb(&memory->control) << 0x18)
            );
        }
    }

    return value;
}



static inline uint32_t gba_memory_read_boot_byte(gba_boot_t* boot,uint32_t address){
    address &= gba_boot_length - 1;

    uint32_t value = 0x00;

    if(boot->gba->cpu.r[15] < gba_boot_length){
        value = boot->data[address];
        value |= (value << 0x18) | (value << 0x10) | (value << 0x08);
        boot->bus = value;
    }
    else{
        value = (boot->bus >> ((address & 0x03) << 0x03)) & 0xFF;
        value |= (value << 0x18) | (value << 0x10) | (value << 0x08); 
    }

    return value;
}

static inline uint32_t gba_memory_read_boot_halfword(gba_boot_t* boot,uint32_t address){
    address &= gba_boot_length - 2;

    uint32_t value = 0x00;

    if(boot->gba->cpu.r[15] < gba_boot_length){
        gba_load16(value,boot->data,address);
        value |= value << 0x10;
        boot->bus = value;
    }
    else{
        value = (boot->bus >> ((address & 0x02) << 0x03)) & 0xFFFF;
        value |= value << 0x10;
    }

    return value;
}

static inline uint32_t gba_memory_read_boot_word(gba_boot_t* boot,uint32_t address){
    address &= gba_boot_length - 4;

    uint32_t value = 0x00;

    if(boot->gba->cpu.r[15] < gba_boot_length){
        gba_load32(value,boot->data,address);
        boot->bus = value;
    }
    else{
        value = boot->bus;
    }

    return value;
}



static inline void gba_memory_write_ewram_byte(gba_memory_t* memory,uint8_t value,uint32_t address){
    address &= gba_ewram_length - 1;
    memory->ewram[address] = value;
}

static inline uint32_t gba_memory_read_ewram_byte(gba_memory_t* memory,uint32_t address){
    address &= gba_ewram_length - 1;
    uint8_t value = memory->ewram[address];
    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00); 
}


static inline void gba_memory_write_ewram_halfword(gba_memory_t* memory,uint16_t value,uint32_t address){
    address &= gba_ewram_length - 2;
    gba_store16(value,memory->ewram,address);
}

static inline uint32_t gba_memory_read_ewram_halfword(gba_memory_t* memory,uint32_t address){
    address &= gba_ewram_length - 2;
    uint16_t value; gba_load16(value,memory->ewram,address);
    return (value << 0x10) | (value << 0x00);
}


static inline void gba_memory_write_ewram_word(gba_memory_t* memory,uint32_t value,uint32_t address){
    address &= gba_ewram_length - 4;
    gba_store32(value,memory->ewram,address);
}

static inline uint32_t gba_memory_read_ewram_word(gba_memory_t* memory,uint32_t address){
    address &= gba_ewram_length - 4;
    uint32_t value; gba_load32(value,memory->ewram,address);
    return value;
}



static inline void gba_memory_write_iwram_byte(gba_memory_t* memory,uint8_t value,uint32_t address){
    address &= gba_iwram_length - 1;
    
    memory->iwram[address] = value;

    uint8_t shift = (address & 0x03) << 0x03;
    memory->iwram_bus = (memory->iwram_bus & ~(0xFFu << shift)) | (value << shift);
}

static inline uint32_t gba_memory_read_iwram_byte(gba_memory_t* memory,uint32_t address){
    address &= gba_iwram_length - 1;

    uint8_t value = memory->iwram[address];

    uint8_t shift = (address & 0x03) << 0x03;
    memory->iwram_bus = (memory->iwram_bus & ~(0xFFu << shift)) | (value << shift);

    return memory->iwram_bus;
}


static inline void gba_memory_write_iwram_halfword(gba_memory_t* memory,uint16_t value,uint32_t address){
    address &= gba_iwram_length - 2;

    gba_store16(value,memory->iwram,address);

    if(address & 0x02){
        memory->iwram_bus = (value << 0x10) | (memory->iwram_bus & 0x0000FFFF);
    }
    else{
        memory->iwram_bus = (memory->iwram_bus & 0xFFFF0000) | value;
    }
}

static inline uint32_t gba_memory_read_iwram_halfword(gba_memory_t* memory,uint32_t address){
    address &= gba_iwram_length - 2;

    uint16_t value; gba_load16(value,memory->iwram,address);

    if(address & 0x02){
        memory->iwram_bus = (value << 0x10) | (memory->iwram_bus & 0x0000FFFF);
    }
    else{
        memory->iwram_bus = (memory->iwram_bus & 0xFFFF0000) | value;

    }
    return memory->iwram_bus;
}


static inline void gba_memory_write_iwram_word(gba_memory_t* memory,uint32_t value,uint32_t address){
    address &= gba_iwram_length - 4;

    gba_store32(value,memory->iwram,address);

    memory->iwram_bus = value;
}

static inline uint32_t gba_memory_read_iwram_word(gba_memory_t* memory,uint32_t address){
    address &= gba_iwram_length - 4;

    gba_load32(memory->iwram_bus,memory->iwram,address);

    return memory->iwram_bus;
}


static inline void gba_memory_poke_iwram_byte(gba_memory_t* memory,uint8_t value,uint32_t address){
    address &= gba_iwram_length - 1;
    memory->iwram[address] = value;
}

static inline uint32_t gba_memory_peek_iwram_byte(gba_memory_t* memory,uint32_t address){
    address &= gba_iwram_length - 1;
    uint8_t value = memory->iwram[address];
    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline uint32_t gba_memory_peek_iwram_halfword(gba_memory_t* memory,uint32_t address){
    address &= gba_iwram_length - 2;
    uint16_t value; gba_load16(value,memory->iwram,address);
    return (value << 0x10) | (value << 0x00);
}


static inline uint32_t gba_memory_peek_iwram_word(gba_memory_t* memory,uint32_t address){
    address &= gba_iwram_length - 4;
    uint32_t value; gba_load32(value,memory->iwram,address);
    return value;
}




static inline void gba_memory_write_cram_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address){
    address &= gba_cram_length - 2;
    ppu->cram[address | 0x00] = value;
    ppu->cram[address | 0x01] = value;
}

static inline uint32_t gba_memory_read_cram_byte(gba_ppu_t* ppu,uint32_t address){
    address &= gba_cram_length - 1;
    uint8_t value = ppu->cram[address];
    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline void gba_memory_write_cram_halfword(gba_ppu_t* ppu,uint16_t value,uint32_t address){
    address &= gba_cram_length - 2;
    gba_store16(value,ppu->cram,address);
}

static inline uint32_t gba_memory_read_cram_halfword(gba_ppu_t* ppu,uint32_t address){
    address &= gba_cram_length - 2;
    uint16_t value; gba_load16(value,ppu->cram,address);
    return (value << 0x10) | (value << 0x00);
}


static inline void gba_memory_write_cram_word(gba_ppu_t* ppu,uint32_t value,uint32_t address){
    address &= gba_cram_length - 4;
    gba_store32(value,ppu->cram,address);
}

static inline uint32_t gba_memory_read_cram_word(gba_ppu_t* ppu,uint32_t address){
    address &= gba_cram_length - 4;
    uint32_t value; gba_load32(value,ppu->cram,address);
    return value;
}



static inline void gba_memory_write_vram_byte(gba_ppu_t* ppu,uint8_t value,uint32_t address){
    address &= 0x1FFFE;
    
    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    if((address < 0x10000) || (ppu->lcd_control.bg_mode >= 3 && address < 0x14000)){

        ppu->vram[address | 0x00] = value;
        ppu->vram[address | 0x01] = value;
    }
}

static inline uint32_t gba_memory_read_vram_byte(gba_ppu_t* ppu,uint32_t address){
    address &= 0x1FFFF;
    
    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    uint8_t value = ppu->vram[address];

    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline void gba_memory_write_vram_halfword(gba_ppu_t* ppu,uint16_t value,uint32_t address){
    address &= 0x1FFFE;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    gba_store16(value,ppu->vram,address);
}

static inline uint32_t gba_memory_read_vram_halfword(gba_ppu_t* ppu,uint32_t address){
    address &= 0x1FFFE;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    uint16_t value; gba_load16(value,ppu->vram,address);

    return (value << 0x10) | (value << 0x00);
}


static inline void gba_memory_write_vram_word(gba_ppu_t* ppu,uint32_t value,uint32_t address){
    address &= 0x1FFFC;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    gba_store32(value,ppu->vram,address);
}

static inline uint32_t gba_memory_read_vram_word(gba_ppu_t* ppu,uint32_t address){
    address &= 0x1FFFC;

    if(address >= gba_vram_length) address = 0x10000 + (address & 0x7FFF);

    uint32_t value; gba_load32(value,ppu->vram,address);
    
    return value;
}


static inline void gba_memory_write_oam_halfword(gba_ppu_t* ppu,uint16_t value,uint32_t address){
    address &= gba_oam_length - 2;
    gba_store16(value,ppu->oam,address);
}

static inline void gba_memory_write_oam_word(gba_ppu_t* ppu,uint32_t value,uint32_t address){
    address &= gba_oam_length - 4;
    gba_store32(value,ppu->oam,address);
}

static inline uint32_t gba_memory_read_oam(gba_ppu_t* ppu,uint32_t address){
    address &= gba_oam_length - 4;
    uint32_t value; gba_load32(value,ppu->oam,address);
    return value;
}



static inline uint8_t gba_memory_read_rom_byte(gba_cartridge_t* cartridge,uint32_t address){
    address &= 0x01FFFFFF;
    if(address < cartridge->rom_length){
        return cartridge->rom[address]; 
    }
    return (address >> ((address & 0x01) ? 0x09 : 0x01)) & 0xFF;
}

static inline uint16_t gba_memory_read_rom_halfword(gba_cartridge_t* cartridge,uint32_t address){
    address &= 0x01FFFFFE;
    if(address < cartridge->rom_length){
        uint16_t value; gba_load16(value,cartridge->rom,address);
        return value;
    }
    else{
        return (address >> 0x01) & 0xFFFF;
    }
}

static inline uint32_t gba_memory_read_rom_word(gba_cartridge_t* cartridge,uint32_t address){
    address &= 0x01FFFFFC;
    if(address < cartridge->rom_length){
        uint32_t value; gba_load32(value,cartridge->rom,address);
        return value;
    }
    return ((((address | 0x02) >> 0x01) & 0xFFFF) << 0x10) | ((((address | 0x00) >> 0x01) & 0xFFFF) << 0x00);
}



static inline void gba_memory_write_rom0_byte(gba_cartridge_t* cartridge,uint8_t value,uint32_t address){
    switch(address){
        // Data
        case 0x080000C4: cartridge->io.data = value & 0x0F; break;
        case 0x080000C5: break;
        // Direction
        case 0x080000C6: cartridge->io.direction = value & 0x0F; break;
        case 0x080000C7: break;
        // Control
        case 0x080000C8: cartridge->io.read_enabled = value & 0x01; break;
        case 0x080000C9: break;
    }
}

static inline uint32_t gba_memory_read_rom0_byte(gba_cartridge_t* cartridge,uint32_t address){
    uint8_t value = 0x00;
    if(cartridge->io.read_enabled){
        switch(address){
            case 0x080000C4: value = cartridge->io.data & 0x0F; break;
            case 0x080000C5: value = 0x00; break;

            case 0x080000C6: value = cartridge->io.direction & 0x0F; break;
            case 0x080000C7: value =  0x00; break;

            case 0x080000C8: value = (cartridge->io.read_enabled ? 0x01 : 0x00); break;
            case 0x080000C9: value = 0x00; break;

            default:         value = gba_memory_read_rom_byte(cartridge,address); break;
        }
    }
    else{
        value = gba_memory_read_rom_byte(cartridge,address);

    }
    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline void gba_memory_write_rom0_halfword(gba_cartridge_t* cartridge,uint16_t value,uint32_t address){
    switch(address & ~0x01){
        // Data
        case 0x080000C4: cartridge->io.data = value & 0x0F; break;
        // Direction
        case 0x080000C6: cartridge->io.direction = value & 0x0F; break;
        // Control
        case 0x080000C8: cartridge->io.read_enabled = value & 0x01; break;
    }
}

static inline uint32_t gba_memory_read_rom0_halfword(gba_cartridge_t* cartridge,uint32_t address){
    uint16_t value = 0x00;
    if(cartridge->io.read_enabled){
        switch(address & ~0x01){
            case 0x080000C4: value = cartridge->io.data & 0x0F; break;
            case 0x080000C6: value = cartridge->io.direction & 0x0F; break;
            case 0x080000C8: value = (cartridge->io.read_enabled ? 0x01 : 0x00); break;
            default:         value = gba_memory_read_rom_halfword(cartridge,address); break;
        }
    }
    else{
        value = gba_memory_read_rom_halfword(cartridge,address);
    }
    return (value << 0x10) | (value << 0x00);
}


static inline void gba_memory_write_rom0_word(gba_cartridge_t* cartridge,uint32_t value,uint32_t address){
    switch(address & ~0x03){
        // Data / Direction
        case 0x080000C4:
            cartridge->io.data = (value >> 0x00) & 0x0F;
            cartridge->io.direction = (value >> 0x10) & 0x0F;
            break;
        // Control
        case 0x080000C8:
            cartridge->io.read_enabled = (value >> 0x00) & 0x01;
            break;
    }
}

static inline uint32_t gba_memory_read_rom0_word(gba_cartridge_t* cartridge,uint32_t address){
    if(cartridge->io.read_enabled){
        switch(address & ~0x03){
            case 0x08000064:
                return ((cartridge->io.direction & 0x0F) << 0x10) | (cartridge->io.data & 0x0F);
            case 0x08000068:
                return (cartridge->io.read_enabled ? 0x01 : 0x00);
            default:
                return gba_memory_read_rom_word(cartridge,address);
        }
    }
    else{
        return gba_memory_read_rom_word(cartridge,address);
    }
}



static inline uint32_t gba_memory_read_rom1_byte(gba_cartridge_t* cartridge,uint32_t address){
    uint8_t value = gba_memory_read_rom_byte(cartridge,address);
    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}

static inline uint32_t gba_memory_read_rom1_halfword(gba_cartridge_t* cartridge,uint32_t address){
    uint16_t value = gba_memory_read_rom_halfword(cartridge,address);
    return (value << 0x10) | (value << 0x00);
}

static inline uint32_t gba_memory_read_rom1_word(gba_cartridge_t* cartridge,uint32_t address){
    return gba_memory_read_rom_word(cartridge,address);
}



static inline void gba_memory_write_rom2_byte(gba_cartridge_t* cartridge,uint8_t value,uint32_t address){
    if(cartridge->backup_type == gba_cartridge_eeprom_backup && (address & cartridge->eeprom_mask) == cartridge->eeprom_address){
        if(!(address & 0x01)){
            gba_eeprom_write(&cartridge->eeprom,value & 0x01);
        }
    }
}

static inline uint32_t gba_memory_read_rom2_byte(gba_cartridge_t* cartridge,uint32_t address){
    uint8_t value = 0x00;
    if(cartridge->backup_type == gba_cartridge_eeprom_backup && (address & cartridge->eeprom_mask) == cartridge->eeprom_address){
        if(address & 0x01){
            value = (address >> 0x09) & 0xFF;
        }
        else{
            value = ((address >> 0x01) & 0xFE) | gba_eeprom_read(&cartridge->eeprom);
        }
    }
    else{
        value = gba_memory_read_rom_byte(cartridge,address);
    }
    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline void gba_memory_write_rom2_halfword(gba_cartridge_t* cartridge,uint16_t value,uint32_t address){
    if(cartridge->backup_type == gba_cartridge_eeprom_backup && (address & cartridge->eeprom_mask) == cartridge->eeprom_address){
        gba_eeprom_write(&cartridge->eeprom,(value >> 0x00) & 0x01);
    }
}

static inline uint32_t gba_memory_read_rom2_halfword(gba_cartridge_t* cartridge,uint32_t address){
    uint16_t value = 0x00;
    if(cartridge->backup_type == gba_cartridge_eeprom_backup && (address & cartridge->eeprom_mask) == cartridge->eeprom_address){
        value = ((address >> 0x01) & 0xFFFE) | gba_eeprom_read(&cartridge->eeprom);
    }
    else{
        value = gba_memory_read_rom_halfword(cartridge,address);
    }
    return (value << 0x10) | (value << 0x00);
}


static inline void gba_memory_write_rom2_word(gba_cartridge_t* cartridge,uint32_t value,uint32_t address){
    if(cartridge->backup_type == gba_cartridge_eeprom_backup && (address & cartridge->eeprom_mask) == cartridge->eeprom_address){
        gba_eeprom_write(&cartridge->eeprom,(value >> 0x00) & 0x01);
        gba_eeprom_write(&cartridge->eeprom,(value >> 0x10) & 0x01);
    }
}

static inline uint32_t gba_memory_read_rom2_word(gba_cartridge_t* cartridge,uint32_t address){
    if(cartridge->backup_type == gba_cartridge_eeprom_backup && (address & cartridge->eeprom_mask) == cartridge->eeprom_address){
        address &= ~0x03;
        uint16_t lo = (((address | 0x00) >> 0x01) & 0xFFFE) | gba_eeprom_read(&cartridge->eeprom);
        uint16_t hi = (((address | 0x02) >> 0x01) & 0xFFFE) | gba_eeprom_read(&cartridge->eeprom);
        return (hi << 0x10) | (lo << 0x00);
    }
    else{
        return gba_memory_read_rom_word(cartridge,address);
    }
}



static inline void gba_memory_write_sram(gba_cartridge_t* cartridge,uint8_t value,uint32_t address){
    switch(cartridge->backup_type){
        case gba_cartridge_sram_backup:{
            if(cartridge->sram_length > 0){
                cartridge->sram[address & cartridge->sram_address_mask] = value;
            }
            break;
        }
        case gba_cartridge_flash_backup:
        case gba_cartridge_flash512_backup:
        case gba_cartridge_flash1m_backup:{
            if(cartridge->flash.length > 0){
                gba_flash_write(&cartridge->flash,value,address);
            }
            break;
        }
    }
}

static inline uint32_t gba_memory_read_sram(gba_cartridge_t* cartridge,uint32_t address){

    // Segundo a ROM de teste none.gba ler a região da SRAM sem nada mapeado retorna 0xFF
    uint8_t value = 0xFF;

    switch(cartridge->backup_type){
        case gba_cartridge_sram_backup:{
            if(cartridge->sram_length > 0){
                value = cartridge->sram[address & cartridge->sram_address_mask];
            }
            break;
        }
        case gba_cartridge_flash_backup:
        case gba_cartridge_flash512_backup:
        case gba_cartridge_flash1m_backup:{
            if(cartridge->flash.length > 0){
                value = gba_flash_read(&cartridge->flash,address);
            }
            break;
        }
    }

    return (value << 0x18) | (value << 0x10) | (value << 0x08) | (value << 0x00);
}


static inline void gba_memory_begin_access(gba_t* gba){
    gba->cpu.idle_parallel_cycles = 0;
    if(__builtin_expect(gba->dma.pending && !gba->dma.running && !gba->memory.bus_locked,0)){
        gba_dma_execute(&gba->dma);
    }
}

static inline void gba_memory_access(gba_t* gba,int cycles){
    gba_add_cycles(gba,cycles);
    gba_prefetch_t* prefetch = &gba->prefetch;
    if(gba_prefetch_need_clock(prefetch)){
        gba_prefetch_clock(prefetch,cycles);
    }
}

static inline void gba_memory_rom_access(gba_t* gba,uint32_t address,bool sequential,bool word){
    if(!(address & 0x1FFFF)) sequential = false;

    uint8_t cycles = 0;

    if(gba->prefetch.head > 0){
        cycles += gba_prefetch_reset(&gba->prefetch);
    }

    uint8_t page = (address >> 24) & 7;
    
    cycles += gba->memory.waitstate_table[page][sequential];

    if(word) cycles += gba->memory.waitstate_table[page][1];
    
    gba_add_cycles(gba,cycles);
}

static inline void gba_memory_sram_access(gba_t* gba,uint32_t address,bool sequential){
    uint8_t cycles = gba->memory.waitstate_table[(address >> 24) & 7][sequential];
    gba_add_cycles(gba,cycles);
}



void gba_memory_write_byte(gba_memory_t* memory,uint8_t value,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,3);
            gba_memory_write_ewram_byte(memory,value,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            gba_memory_write_iwram_byte(memory,value,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            gba_memory_write_register_byte(memory,value,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,1);
            gba_memory_write_cram_byte(&memory->gba->ppu,value,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,1);
            gba_memory_write_vram_byte(&memory->gba->ppu,value,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            // 8-bit writes to OAM are ignored
            break;
        // ROM 0
        case 0x08: case 0x09:
            gba_memory_rom_access(memory->gba,address,sequential,false);
            gba_memory_write_rom0_byte(&memory->gba->cartridge,value,address);
            break;
        // ROM 1
        case 0x0A: case 0x0B:
            gba_memory_rom_access(memory->gba,address,sequential,false);
            break;
        // ROM 2
        case 0x0C: case 0x0D:
            gba_memory_rom_access(memory->gba,address,sequential,false);
            gba_memory_write_rom2_byte(&memory->gba->cartridge,value,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            gba_memory_write_sram(&memory->gba->cartridge,value,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }
}

uint8_t gba_memory_read_byte(gba_memory_t* memory,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // BIOS
        case 0x00:
            gba_memory_access(memory->gba,1);
            if(memory->gba->boot.inserted && address < gba_boot_length){
                memory->bus = gba_memory_read_boot_byte(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,3);
            memory->bus = gba_memory_read_ewram_byte(memory,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_iwram_byte(memory,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_register_byte(memory,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_cram_byte(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_vram_byte(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            gba_memory_rom_access(memory->gba,address,sequential,false);
            memory->bus = gba_memory_read_rom0_byte(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            gba_memory_rom_access(memory->gba,address,sequential,false);
            memory->bus = gba_memory_read_rom1_byte(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            gba_memory_rom_access(memory->gba,address,sequential,false);
            memory->bus = gba_memory_read_rom2_byte(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            memory->bus = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }

    return (memory->bus >> ((address & 0x03) << 0x03)) & 0xFF;
}


void gba_memory_write_halfword(gba_memory_t* memory,uint16_t value,uint32_t address,bool sequential){
    
    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,3);
            gba_memory_write_ewram_halfword(memory,value,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            gba_memory_write_iwram_halfword(memory,value,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            gba_memory_write_register_halfword(memory,value,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,1);
            gba_memory_write_cram_halfword(&memory->gba->ppu,value,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,1);
            gba_memory_write_vram_halfword(&memory->gba->ppu,value,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            gba_memory_write_oam_halfword(&memory->gba->ppu,value,address);
            break;
        // ROM 0
        case 0x08: case 0x09:
            gba_memory_rom_access(memory->gba,address & ~0x01,sequential,false);
            gba_memory_write_rom0_halfword(&memory->gba->cartridge,value,address);
            break;
        // ROM 1
        case 0x0A: case 0x0B:
            gba_memory_rom_access(memory->gba,address & ~0x01,sequential,false);
            break;
        // ROM 2
        case 0x0C: case 0x0D:
            gba_memory_rom_access(memory->gba,address & ~0x01,sequential,false);
            gba_memory_write_rom2_halfword(&memory->gba->cartridge,value,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            gba_memory_write_sram(&memory->gba->cartridge,(value >> ((address & 0x01) << 0x03)) & 0xFF,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }
}

uint16_t gba_memory_read_halfword(gba_memory_t* memory,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // BIOS
        case 0x00:
            gba_memory_access(memory->gba,1);
            if(memory->gba->boot.inserted && address < gba_boot_length){
                memory->bus = gba_memory_read_boot_halfword(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,3);
            memory->bus = gba_memory_read_ewram_halfword(memory,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_iwram_halfword(memory,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_register_halfword(memory,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_cram_halfword(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_vram_halfword(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            gba_memory_rom_access(memory->gba,address & ~0x01,sequential,false);
            memory->bus = gba_memory_read_rom0_halfword(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            gba_memory_rom_access(memory->gba,address & ~0x01,sequential,false);
            memory->bus = gba_memory_read_rom1_halfword(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            gba_memory_rom_access(memory->gba,address & ~0x01,sequential,false);
            memory->bus = gba_memory_read_rom2_halfword(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            memory->bus = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }

    return (memory->bus >> ((address & 0x02) << 0x03)) & 0xFFFF;
}


void gba_memory_write_word(gba_memory_t* memory,uint32_t value,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,6);
            gba_memory_write_ewram_word(memory,value,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            gba_memory_write_iwram_word(memory,value,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            gba_memory_write_register_word(memory,value,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,2);
            gba_memory_write_cram_word(&memory->gba->ppu,value,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,2);
            gba_memory_write_vram_word(&memory->gba->ppu,value,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            gba_memory_write_oam_word(&memory->gba->ppu,value,address);
            break;
        // ROM 0
        case 0x08: case 0x09:
            gba_memory_rom_access(memory->gba,address & ~0x03,sequential,true);
            gba_memory_write_rom0_word(&memory->gba->cartridge,value,address);
            break;
        // ROM 1
        case 0x0A: case 0x0B:
            gba_memory_rom_access(memory->gba,address & ~0x03,sequential,true);
            break;
        // ROM 2
        case 0x0C: case 0x0D:
            gba_memory_rom_access(memory->gba,address & ~0x03,sequential,true);
            gba_memory_write_rom2_word(&memory->gba->cartridge,value,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            gba_memory_write_sram(&memory->gba->cartridge,(value >> ((address & 0x03) << 0x03)) & 0xFF,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }
}

uint32_t gba_memory_read_word(gba_memory_t* memory,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // BIOS
        case 0x00:
            gba_memory_access(memory->gba,1);
            if(memory->gba->boot.inserted && address < gba_boot_length){
                memory->bus = gba_memory_read_boot_word(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,6);
            memory->bus = gba_memory_read_ewram_word(memory,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_iwram_word(memory,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_register_word(memory,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,2);
            memory->bus = gba_memory_read_cram_word(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,2);
            memory->bus = gba_memory_read_vram_word(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            gba_memory_rom_access(memory->gba,address & ~0x03,sequential,true);
            memory->bus = gba_memory_read_rom0_word(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            gba_memory_rom_access(memory->gba,address & ~0x03,sequential,true);
            memory->bus = gba_memory_read_rom1_word(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            gba_memory_rom_access(memory->gba,address & ~0x03,sequential,true);
            memory->bus = gba_memory_read_rom2_word(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            memory->bus = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }

    return memory->bus;
}



uint16_t gba_memory_fetch_halfword(gba_memory_t* memory,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // BIOS
        case 0x00:
            gba_memory_access(memory->gba,1);
            if(memory->gba->boot.inserted && address < gba_boot_length){
                memory->bus = gba_memory_read_boot_halfword(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,3);
            memory->bus = gba_memory_read_ewram_halfword(memory,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_iwram_halfword(memory,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_register_halfword(memory,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_cram_halfword(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_vram_halfword(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            gba_prefetch_halfword_access(&memory->gba->prefetch,address,sequential);
            memory->bus = gba_memory_read_rom0_halfword(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            gba_prefetch_halfword_access(&memory->gba->prefetch,address,sequential);
            memory->bus = gba_memory_read_rom1_halfword(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            gba_prefetch_halfword_access(&memory->gba->prefetch,address,sequential);
            memory->bus = gba_memory_read_rom2_halfword(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            memory->bus = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }

    return (memory->bus >> ((address & 0x02) << 0x03)) & 0xFFFF;
}

uint32_t gba_memory_fetch_word(gba_memory_t* memory,uint32_t address,bool sequential){

    gba_memory_begin_access(memory->gba);

    switch(address >> 24){
        // BIOS
        case 0x00:
            gba_memory_access(memory->gba,1);
            if(memory->gba->boot.inserted && address < gba_boot_length){
                memory->bus = gba_memory_read_boot_word(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            gba_memory_access(memory->gba,6);
            memory->bus = gba_memory_read_ewram_word(memory,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_iwram_word(memory,address);
            break;
        // I/O
        case 0x04:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_register_word(memory,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_access(memory->gba,2);
            memory->bus = gba_memory_read_cram_word(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_access(memory->gba,2);
            memory->bus = gba_memory_read_vram_word(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            gba_memory_access(memory->gba,1);
            memory->bus = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            gba_prefetch_word_access(&memory->gba->prefetch,address,sequential);
            memory->bus = gba_memory_read_rom0_word(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            gba_prefetch_word_access(&memory->gba->prefetch,address,sequential);
            memory->bus = gba_memory_read_rom1_word(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            gba_prefetch_word_access(&memory->gba->prefetch,address,sequential);
            memory->bus = gba_memory_read_rom2_word(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_sram_access(memory->gba,address,sequential);
            memory->bus = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
        default:
            gba_memory_access(memory->gba,1);
            break;
    }

    return memory->bus;
}



void gba_memory_poke_byte(gba_memory_t* memory,uint8_t value,uint32_t address){
    switch(address >> 24){
        // EWRAM
        case 0x02:
            gba_memory_write_ewram_byte(memory,value,address);
            break;
        // IWRAM
        case 0x03:
            gba_memory_poke_iwram_byte(memory,value,address);
            break;
        // I/O
        case 0x04:
            gba_memory_write_register_byte(memory,value,address);
            break;
        // CRAM
        case 0x05:
            gba_memory_write_cram_byte(&memory->gba->ppu,value,address);
            break;
        // VRAM
        case 0x06:
            gba_memory_write_vram_byte(&memory->gba->ppu,value,address);
            break;
        // OAM
        case 0x07:
            break;
        // ROM
        case 0x08: case 0x09:
            gba_memory_write_rom0_byte(&memory->gba->cartridge,value,address);
            break;
        case 0x0A: case 0x0B:
            break;
        case 0x0C: case 0x0D:
            gba_memory_write_rom2_byte(&memory->gba->cartridge,value,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            gba_memory_write_sram(&memory->gba->cartridge,value,address);
            break;
    }
}

uint8_t gba_memory_peek_byte(gba_memory_t* memory,uint32_t address){

    uint32_t value = memory->bus;

    switch(address >> 24){
        // BIOS
        case 0x00:
            if(memory->gba->boot.inserted && address < gba_boot_length){
                value = gba_memory_read_boot_byte(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            value = gba_memory_read_ewram_byte(memory,address);
            break;
        // IWRAM
        case 0x03:
            value = gba_memory_peek_iwram_byte(memory,address);
            break;
        // I/O
        case 0x04:
            value = gba_memory_read_register_byte(memory,address);
            break;
        // CRAM
        case 0x05:
            value = gba_memory_read_cram_byte(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            value = gba_memory_read_vram_byte(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            value = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            value = gba_memory_read_rom0_byte(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            value = gba_memory_read_rom1_byte(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            value = gba_memory_read_rom2_byte(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            value = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
    }

    return (value >> ((address & 0x03) << 0x03)) & 0xFF;
}

uint16_t gba_memory_peek_halfword(gba_memory_t* memory,uint32_t address){

    uint32_t value = memory->bus;

    switch(address >> 24){
        // BIOS
        case 0x00:
            if(memory->gba->boot.inserted && address < gba_boot_length){
                value = gba_memory_read_boot_halfword(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            value = gba_memory_read_ewram_halfword(memory,address);
            break;
        // IWRAM
        case 0x03:
            value = gba_memory_peek_iwram_halfword(memory,address);
            break;
        // I/O
        case 0x04:
            value = gba_memory_read_register_halfword(memory,address);
            break;
        // CRAM
        case 0x05:
            value = gba_memory_read_cram_halfword(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            value = gba_memory_read_vram_halfword(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            value = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            value = gba_memory_read_rom0_halfword(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            value = gba_memory_read_rom1_halfword(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            value = gba_memory_read_rom2_halfword(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            value = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
    }

    return (value >> ((address & 0x02) << 0x03)) & 0xFFFF;
}

uint32_t gba_memory_peek_word(gba_memory_t* memory,uint32_t address){
    
    uint32_t value = memory->bus;

    switch(address >> 24){
        // BIOS
        case 0x00:
            if(memory->gba->boot.inserted && address < gba_boot_length){
                value = gba_memory_read_boot_word(&memory->gba->boot,address);
            }
            break;
        // EWRAM
        case 0x02:
            value = gba_memory_read_ewram_word(memory,address);
            break;
        // IWRAM
        case 0x03:
            value = gba_memory_peek_iwram_word(memory,address);
            break;
        // I/O
        case 0x04:
            value = gba_memory_read_register_word(memory,address);
            break;
        // CRAM
        case 0x05:
            value = gba_memory_read_cram_word(&memory->gba->ppu,address);
            break;
        // VRAM
        case 0x06:
            value = gba_memory_read_vram_word(&memory->gba->ppu,address);
            break;
        // OAM
        case 0x07:
            value = gba_memory_read_oam(&memory->gba->ppu,address);
            break;
        // ROM
        case 0x08: case 0x09:
            value = gba_memory_read_rom0_word(&memory->gba->cartridge,address);
            break;
        case 0x0A: case 0x0B:
            value = gba_memory_read_rom1_word(&memory->gba->cartridge,address);
            break;
        case 0x0C: case 0x0D:
            value = gba_memory_read_rom2_word(&memory->gba->cartridge,address);
            break;
        // SRAM
        case 0x0E: case 0x0F:
            value = gba_memory_read_sram(&memory->gba->cartridge,address);
            break;
    }

    return value;
}



void gba_memory_update_waitstate_table(gba_memory_t* memory){
    static const uint8_t ws_first_access[4] = {5,4,3,9};
    static const uint8_t ws0_second_access[2] = {3,2};
    static const uint8_t ws1_second_access[2] = {5,2};
    static const uint8_t ws2_second_access[2] = {9,2};

    gba_waitstate_control_t* control = &memory->waitstate_control;
    uint8_t (*table)[2] = memory->waitstate_table;

    table[0][0] = table[1][0] = ws_first_access[control->ws0_first_access];
    table[0][1] = table[1][1] = ws0_second_access[control->ws0_second_access];

    table[2][0] = table[3][0] = ws_first_access[control->ws1_first_access];
    table[2][1] = table[3][1] = ws1_second_access[control->ws1_second_access];

    table[4][0] = table[5][0] = ws_first_access[control->ws2_first_access];
    table[4][1] = table[5][1] = ws2_second_access[control->ws2_second_access];

    table[6][0] = table[7][0] = ws_first_access[control->ws_sram];
    table[6][1] = table[7][1] = ws_first_access[control->ws_sram];

    gba_prefetch_t* prefetch = &memory->gba->prefetch;
    memcpy(prefetch->waitstate_table,memory->waitstate_table,sizeof(prefetch->waitstate_table));
}


void gba_memory_write_waitstate_control_lsb(gba_memory_t* memory,uint8_t value){
    gba_waitstate_control_t* control = &memory->waitstate_control;

    control->ws_sram = value & 0x03;
    control->ws0_first_access = (value >> 0x02) & 0x03;
    control->ws0_second_access = (value & 0x10) != 0x00;
    control->ws1_first_access = (value >> 0x05) & 0x03;
    control->ws1_second_access = (value & 0x80) != 0x00;

    gba_memory_update_waitstate_table(memory);
}

uint8_t gba_memory_read_waitstate_control_lsb(gba_memory_t* memory){
    gba_waitstate_control_t* control = &memory->waitstate_control;
    return (
        ((control->ws_sram & 0x03) << 0x00) |
        ((control->ws0_first_access & 0x03) << 0x02) |
        (control->ws0_second_access ? 0x10 : 0x00) |
        ((control->ws1_first_access & 0x03) << 0x05) |
        (control->ws1_second_access ? 0x80 : 0x00)
    );
}

void gba_memory_write_waitstate_control_msb(gba_memory_t* memory,uint8_t value){
    gba_waitstate_control_t* control = &memory->waitstate_control;

    control->ws2_first_access = value & 0x03;
    control->ws2_second_access = (value & 0x04) != 0x00;
    control->phi = (value >> 0x03) & 0x03;

    control->prefetch_enabled = (value & 0x40) != 0x00;

    memory->gba->prefetch.enabled = control->prefetch_enabled;
    
    gba_memory_update_waitstate_table(memory);
}

uint8_t gba_memory_read_waitstate_control_msb(gba_memory_t* memory){
    gba_waitstate_control_t* control = &memory->waitstate_control;
    return (
        ((control->ws2_first_access & 0x03) << 0x00) |
        (control->ws2_second_access ? 0x04 : 0x00) |
        ((control->phi & 0x03) << 0x03) |
        (control->prefetch_enabled ? 0x40 : 0x00)
    );
}



void gba_memory_reset(gba_memory_t* memory){
    memset(memory->ewram,0x00,sizeof(memory->ewram));
    memset(memory->iwram,0x00,sizeof(memory->iwram));

    memset(&memory->waitstate_control,0x00,sizeof(memory->waitstate_control));

    memory->gba->prefetch.enabled = false;

    gba_memory_update_waitstate_table(memory);
    
    memory->post_boot = false;
    
    gba_memory_control_t* control = &memory->control;
    control->wram_disabled = false;
    control->unknown0 = 0x00;
    control->cgb_bootrom_disabled = false;
    control->ewram_enabled = true;
    control->wram_waitstate = 0x0D;
    control->unknown1 = 0x00;

    memory->bus_locked = false;
    memory->iwram_bus = 0x00;
    memory->bus = 0x00;
}