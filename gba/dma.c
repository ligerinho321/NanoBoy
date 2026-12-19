#include "dma.h"
#include "gba.h"

#define gba_dma_address_in_rom(address) (address >= 0x08000000 && address < 0x0E000000)

static const uint32_t gba_dma_src_mask[4] = {
    0x07FFFFFF,0x0FFFFFFF,0x0FFFFFFF,0x0FFFFFFF
};

static const uint32_t gba_dma_dst_mask[4] = {
    0x07FFFFFF,0x07FFFFFF,0x07FFFFFF,0x0FFFFFFF
};

static const uint16_t gba_dma_count_mask[4] = {
    0x3FFF,0x3FFF,0x3FFF,0xFFFF
};

static const int gba_dma_src_addressing[4] = {
    1,-1,0,0
};

static const int gba_dma_dst_addressing[4] = {
    1,-1,0,1
};


void gba_dma_init(gba_dma_t* dma,gba_t* gba){
    dma->gba = gba;

    dma->register_descriptor = (gba_io_descriptor_t){
        .write_byte = gba_dma_write_register_byte,
        .read_byte = gba_dma_read_register_byte,

        .write_halfword = gba_dma_write_register_halfword,
        .read_halfword = gba_dma_read_register_halfword,

        .write_word = gba_dma_write_register_word,
        .read_word = gba_dma_read_register_word,

        .data = dma
    };
}


void gba_dma_ch0_pending(gba_t* gba){
    gba->dma.pending |= 0x01;
    gba_schedule_remove(gba,gba_event_dma_ch0_pending);
}

void gba_dma_ch1_pending(gba_t* gba){
    gba->dma.pending |= 0x02;
    gba_schedule_remove(gba,gba_event_dma_ch1_pending);
}

void gba_dma_ch2_pending(gba_t* gba){
    gba->dma.pending |= 0x04;
    gba_schedule_remove(gba,gba_event_dma_ch2_pending);
}

void gba_dma_ch3_pending(gba_t* gba){
    gba->dma.pending |= 0x08;
    gba_schedule_remove(gba,gba_event_dma_ch3_pending);
}


void gba_dma_trigger_channel(gba_dma_t* dma,uint8_t index,uint8_t trigger){
    gba_dma_channel_t* channel = dma->channel + index;

    if(channel->control.enabled && channel->control.trigger == trigger){

        uint8_t delay = 2;

        if(trigger == gba_dma_special_trigger){
            if((index == 1 || index == 2)){
                delay = 3;
            }
            else if(index == 3){
                delay = 5;
            }
        }

        gba_schedule_add(dma->gba,gba_event_dma_ch0_pending + index,dma->gba->cycle + delay);
    }
}

void gba_dma_trigger(gba_dma_t* dma,uint8_t trigger){
    for(uint8_t i = 0; i < 4; ++i){
        gba_dma_trigger_channel(dma,i,trigger);
    }
}


static inline void gba_dma_idle_cycle(gba_dma_t* dma){
    gba_add_cycles(dma->gba,1);
    
    gba_prefetch_t* prefetch = &dma->gba->prefetch;
    
    if(gba_prefetch_need_clock(prefetch)){
        gba_prefetch_clock(prefetch,1);
    }
}

static inline void gba_dma_bios_access(gba_t* gba){
    gba_add_cycles(gba,1);
    gba_prefetch_t* prefetch = &gba->prefetch;
    if(gba_prefetch_need_clock(prefetch)){
        gba_prefetch_clock(prefetch,1);
    }
}


static int gba_dma_pending_index(gba_dma_t* dma){
    for(int i = 0; i < 4; ++i){
        if(dma->pending & (0x01 << i)){
            return i;
        }
    }
    return -1;
}


uint64_t gba_dma_execute(gba_dma_t* dma){

    int pending_index = gba_dma_pending_index(dma);

    if(pending_index == -1) return 0;

    dma->running = true;

    uint64_t start_cycle = dma->gba->cycle;
    
    gba_dma_idle_cycle(dma);

    do{
        gba_dma_execute_channel(dma,pending_index);
        pending_index = gba_dma_pending_index(dma);
    }while(pending_index >= 0);

    gba_dma_idle_cycle(dma);

    dma->running = false;

    return dma->gba->cycle - start_cycle;
}


void gba_dma_execute_channel(gba_dma_t* dma,uint8_t index){

    gba_memory_t* memory = &dma->gba->memory;
    gba_dma_channel_t* channel = dma->channel + index;
    gba_dma_control_t* control = &channel->control;

    uint32_t count = channel->latch_count;
    bool word = control->word;
    uint8_t dst_addressing = control->dst;

    if(control->trigger == gba_dma_fifo_trigger && (index == 1 || index == 2)){
        count = 4;
        word = true;
        dst_addressing = gba_dma_fixed_addressing;
    }
    else if(!count){
        count = (index == 3) ? 0x10000 : 0x4000;
    }

    uint32_t width = word ? 4 : 2;

    uint32_t boundary = 0x20000 - width;

    uint32_t src_offset = width * gba_dma_src_addressing[control->src];
    uint32_t dst_offset = width * gba_dma_dst_addressing[dst_addressing];

    if(word){
        channel->latch_src_address &= ~0x03;
        channel->latch_dst_address &= ~0x03;
    }
    else{
        channel->latch_src_address &= ~0x01;
        channel->latch_dst_address &= ~0x01;
    }

    uint32_t src_address_mask = gba_dma_src_mask[index];
    uint32_t dst_address_mask = gba_dma_dst_mask[index];
    
    bool src_sequential = false;
    bool dst_sequential = false;

    bool src_in_rom = false;
    bool dst_in_rom = false;

    uint32_t rom_address = 0x00000;
    bool use_rom_address = false;

    while(count-- && channel->control.enabled){

        if(src_in_rom != gba_dma_address_in_rom(channel->latch_src_address)){
            if(!src_in_rom){
                if(!use_rom_address){
                    use_rom_address = true;
                    rom_address = channel->latch_src_address;
                    src_sequential = false;
                }
                src_in_rom = true;
            }
            else{
                src_in_rom = false;
                src_sequential = false;
            }
        }
        if(dst_in_rom != gba_dma_address_in_rom(channel->latch_dst_address)){
            if(!dst_in_rom){
                if(!use_rom_address){
                    use_rom_address = true;
                    rom_address = channel->latch_dst_address;
                    dst_sequential = false;
                }
                else{
                    dst_sequential = true;
                }
                dst_in_rom = true;
            }
            else{
                dst_in_rom = false;
                dst_sequential = false;
            }
        }

        uint32_t src_address = src_in_rom ? rom_address : channel->latch_src_address;
        uint32_t dst_address = dst_in_rom ? rom_address : channel->latch_dst_address;

        uint32_t value = 0x00;

        if(src_address >= 0x02000000){
            if(word){
                value = gba_memory_read_word(memory,src_address,src_sequential);
                channel->bus = value;
            }
            else{
                value = gba_memory_read_halfword(memory,src_address,src_sequential);
                channel->bus = (value << 0x10) | value;
            }
        }
        else{
            gba_dma_bios_access(dma->gba);
            if(word){
                value = channel->bus;
            }
            else{
                value = (channel->bus >> ((dst_address & 0x02) ? 0x10 : 0x00)) & 0xFFFF;
            }
        }

        if(word){
            gba_memory_write_word(memory,value,dst_address,dst_sequential);
        }
        else{
            gba_memory_write_halfword(memory,value,dst_address,dst_sequential);
        }

        if(src_in_rom && (channel->latch_src_address & 0x1FFFF) == boundary){
            src_sequential = false;
        }
        else{
            src_sequential = true;
        }
        
        if(!src_in_rom && dst_in_rom && (channel->latch_dst_address & 0x1FFFF) == boundary){
            dst_sequential = false;
        }
        else{
            dst_sequential = true;
        }

        if(use_rom_address){
            rom_address += width;
            if(!(rom_address & 0x1FFFF)){
                src_in_rom = false;
                dst_in_rom = false;
                use_rom_address = false;
            }
        }

        channel->latch_src_address = (channel->latch_src_address + src_offset) & src_address_mask;
        channel->latch_dst_address = (channel->latch_dst_address + dst_offset) & dst_address_mask;

        for(int i = 0; i < index; ++i){
            if(dma->pending & (0x01 << i)){
                gba_dma_execute_channel(dma,i);
                
                src_in_rom = false;
                dst_in_rom = false;
                use_rom_address = false;
            }
        }
    }

    dma->pending &= ~(0x01 << index);

    // Segundo a ROM de teste dma_repeat_immediate.gba o repeat é ignorado sé o DMA for do tipo Immediately
    if(
        !channel->control.repeat ||
        (channel->control.trigger == gba_dma_immediately_trigger) ||
        (index == 3 && control->trigger == gba_dma_video_capture_trigger && dma->gba->ppu.scanline >= gba_vblank_start_scanline + 1)
    ){
        channel->control.enabled = false;
    }
    else{
        channel->latch_count = channel->count;

        if(channel->control.dst == gba_dma_increment_reload_addressing){
            channel->latch_dst_address = channel->dst_address;
        }
    }

    if(channel->control.irq_enabled){
        gba_interrupt_request(dma->gba,gba_interrupt_dma0_flag << index,1);
    }

    // Após a transferencia a proxima busca por opcode deve ser N-Sequential (force-nseq-access.gba)
    dma->gba->cpu.pipeline.sequential = false;
}



static void gba_dma_write_src_address_byte(gba_dma_t* dma,uint8_t index,uint8_t value,uint32_t address){
    gba_dma_channel_t* channel = dma->channel + index;
    
    uint8_t shift = (address & 0x03) << 0x03;

    channel->src_address = (channel->src_address & ~(0xFFu << shift)) | ((uint32_t)value << shift);

    channel->src_address &= gba_dma_src_mask[index];
}

static void gba_dma_write_src_address_halfword(gba_dma_t* dma,uint8_t index,uint16_t value,uint32_t address){
    gba_dma_channel_t* channel = dma->channel + index;
    
    if(address & 0x02){
        channel->src_address = ((uint32_t)value << 0x10) | (channel->src_address & 0x0000FFFF);
    }
    else{
        channel->src_address = (channel->src_address & 0xFFFF0000) | value;
    }

    channel->src_address &= gba_dma_src_mask[index];
}


static void gba_dma_write_dst_address_byte(gba_dma_t* dma,uint8_t index,uint8_t value,uint32_t address){
    gba_dma_channel_t* channel = dma->channel + index;
    
    uint8_t shift = (address & 0x03) << 0x03;
    
    channel->dst_address = (channel->dst_address & ~(0xFFu << shift)) | ((uint32_t)value << shift);

    channel->dst_address &= gba_dma_dst_mask[index];
}

static void gba_dma_write_dst_address_halfword(gba_dma_t* dma,uint8_t index,uint16_t value,uint32_t address){
    gba_dma_channel_t* channel = dma->channel + index;

    if(address & 0x02){
        channel->dst_address = ((uint32_t)value << 0x10) | (channel->dst_address & 0x0000FFFF);
    }
    else{
        channel->dst_address = (channel->dst_address & 0xFFFF0000) | value;
    }

    channel->dst_address &= gba_dma_dst_mask[index];
}


static void gba_dma_write_count_byte(gba_dma_t* dma,uint8_t index,uint8_t value,uint32_t address){
    gba_dma_channel_t* channel = dma->channel + index;
    
    if(address & 0x01){
        channel->count = ((uint16_t)value << 0x08) | (channel->count & 0xFF);
    }
    else{
        channel->count = (channel->count & 0xFF00) | value;
    }

    channel->count &= gba_dma_count_mask[index];
}


static void gba_dma_write_control_lsb(gba_dma_t* dma,uint8_t index,uint8_t value){
    gba_dma_control_t* control = &dma->channel[index].control;

    control->dst = (value >> 0x05) & 0x03;
    control->src = (control->src & 0x02) | ((value >> 0x07) & 0x01);
}

static void gba_dma_write_control_msb(gba_dma_t* dma,uint8_t index,uint8_t value){
    gba_dma_channel_t* channel = dma->channel + index;
    gba_dma_control_t* control = &channel->control;

    control->src = ((value & 0x01) << 0x01) | (control->src & 0x01);
    
    control->repeat = (value & 0x02) != 0x00;
    
    control->word = (value & 0x04) != 0x00;

    if(index == 3) control->drq = (value & 0x08) != 0x00;

    control->trigger = (value >> 0x04) & 0x03;

    control->irq_enabled = (value & 0x40) != 0x00;

    bool enabled = (value & 0x80) != 0x00;

    if(!control->enabled && enabled){
        
        control->enabled = true;

        channel->latch_src_address = channel->src_address;
        channel->latch_dst_address = channel->dst_address;
        channel->latch_count = channel->count;

        gba_dma_trigger_channel(dma,index,gba_dma_immediately_trigger);
    }
    else{
        control->enabled = enabled;
    }
}


static uint8_t gba_dma_read_control_lsb(gba_dma_channel_t* channel){
    gba_dma_control_t* control = &channel->control;
    return (
        ((control->src & 0x01) << 0x07) |
        (control->dst << 0x05)
    );
}

static uint8_t gba_dma_read_control_msb(gba_dma_channel_t* channel){
    gba_dma_control_t* control = &channel->control;
    return (
        (control->enabled << 0x07) |
        (control->irq_enabled << 0x06) |
        (control->trigger << 0x04) |
        (control->drq << 0x03) |
        (control->word << 0x02) |
        (control->repeat << 0x01) |
        ((control->src & 0x02) >> 0x01)
    );
}



void gba_dma_write_register_byte(void* data,uint8_t value,uint16_t address){

    gba_dma_t* dma = (gba_dma_t*)data;

    switch(address){
        // DMA0 Src Address
        case 0x00B0: case 0x00B1: case 0x00B2: case 0x00B3:
            gba_dma_write_src_address_byte(dma,0,value,address);
            break;
        // DMA0 Dst Address
        case 0x00B4: case 0x00B5: case 0x00B6: case 0x00B7:
            gba_dma_write_dst_address_byte(dma,0,value,address);
            break;
        // DMA0 Count
        case 0x00B8: case 0x00B9:
            gba_dma_write_count_byte(dma,0,value,address);
            break;
        // DMA0 Control
        case 0x00BA: gba_dma_write_control_lsb(dma,0,value); break;
        case 0x00BB: gba_dma_write_control_msb(dma,0,value); break;


        // DMA1 Src Address
        case 0x00BC: case 0x00BD: case 0x00BE: case 0x00BF:
            gba_dma_write_src_address_byte(dma,1,value,address);
            break;
        // DMA1 Dst Address
        case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3:
            gba_dma_write_dst_address_byte(dma,1,value,address);
            break;
        // DMA1 Count
        case 0x00C4: case 0x00C5:
            gba_dma_write_count_byte(dma,1,value,address);
            break;
        // DMA1 Control
        case 0x00C6: gba_dma_write_control_lsb(dma,1,value); break;
        case 0x00C7: gba_dma_write_control_msb(dma,1,value); break;


        // DMA2 Src Address
        case 0x00C8: case 0x00C9: case 0x00CA: case 0x00CB:
            gba_dma_write_src_address_byte(dma,2,value,address);
            break;
        // DMA2 Dst Address
        case 0x00CC: case 0x00CD: case 0x00CE: case 0x00CF:
            gba_dma_write_dst_address_byte(dma,2,value,address);
            break;
        // DMA2 Count
        case 0x00D0: case 0x00D1:
            gba_dma_write_count_byte(dma,2,value,address);
            break;
        // DMA2 Control
        case 0x00D2: gba_dma_write_control_lsb(dma,2,value); break;
        case 0x00D3: gba_dma_write_control_msb(dma,2,value); break;


        // DMA3 Src Address
        case 0x00D4: case 0x00D5: case 0x00D6: case 0x00D7:
            gba_dma_write_src_address_byte(dma,3,value,address);
            break;
        // DMA3 Dst Address
        case 0x00D8: case 0x00D9: case 0x00DA: case 0x00DB:
            gba_dma_write_dst_address_byte(dma,3,value,address);
            break;
        // DMA3 Count
        case 0x00DC: case 0x00DD:
            gba_dma_write_count_byte(dma,3,value,address);
            break;
        // DMA3 Control
        case 0x00DE: gba_dma_write_control_lsb(dma,3,value); break;
        case 0x00DF: gba_dma_write_control_msb(dma,3,value); break;
    }
}

uint8_t gba_dma_read_register_byte(void* data,uint16_t address){

    gba_dma_t* dma = (gba_dma_t*)data;

    uint8_t value = gba_memory_bus_byte(&dma->gba->memory,address);

    switch(address){
        // DMA0 Count
        case 0x00B8: value = 0x00; break;
        case 0x00B9: value = 0x00; break;
        // DMA0 Control
        case 0x00BA: value = gba_dma_read_control_lsb(dma->channel + 0); break;
        case 0x00BB: value = gba_dma_read_control_msb(dma->channel + 0); break;

        // DMA1 Count
        case 0x00C4: value = 0x00; break;
        case 0x00C5: value = 0x00; break;
        // DMA1 Control
        case 0x00C6: value = gba_dma_read_control_lsb(dma->channel + 1); break;
        case 0x00C7: value = gba_dma_read_control_msb(dma->channel + 1); break;

        // DMA2 Count
        case 0x00D0: value = 0x00; break;
        case 0x00D1: value = 0x00; break;
        // DMA2 Control
        case 0x00D2: value = gba_dma_read_control_lsb(dma->channel + 2); break;
        case 0x00D3: value = gba_dma_read_control_msb(dma->channel + 2); break;

        // DMA3 Count
        case 0x00DC: value = 0x00; break;
        case 0x00DD: value = 0x00; break;
        // DMA3 Control
        case 0x00DE: value = gba_dma_read_control_lsb(dma->channel + 3); break;
        case 0x00DF: value = gba_dma_read_control_msb(dma->channel + 3); break;
    }

    return value;
}


void gba_dma_write_register_halfword(void* data,uint16_t value,uint16_t address){
    gba_dma_t* dma = (gba_dma_t*)data;

    switch(address){
        // DMA0 Src Address
        case 0x00B0: case 0x00B2:
            gba_dma_write_src_address_halfword(dma,0,value,address);
            break;
        // DMA0 Dst Address
        case 0x00B4: case 0x00B6:
            gba_dma_write_dst_address_halfword(dma,0,value,address);
            break;
        // DMA0 Count
        case 0x00B8:
            dma->channel[0].count = value & gba_dma_count_mask[0];
            break;
        // DMA0 Control
        case 0x00BA:
            gba_dma_write_control_lsb(dma,0,(value >> 0x00) & 0xFF);
            gba_dma_write_control_msb(dma,0,(value >> 0x08) & 0xFF);
            break;


        // DMA1 Src Address
        case 0x00BC: case 0x00BE:
            gba_dma_write_src_address_halfword(dma,1,value,address);
            break;
        // DMA1 Dst Address
        case 0x00C0: case 0x00C2:
            gba_dma_write_dst_address_halfword(dma,1,value,address);
            break;
        // DMA1 Count
        case 0x00C4:
            dma->channel[1].count = value & gba_dma_count_mask[1];
            break;
        // DMA1 Control
        case 0x00C6:
            gba_dma_write_control_lsb(dma,1,(value >> 0x00) & 0xFF);
            gba_dma_write_control_msb(dma,1,(value >> 0x08) & 0xFF);
            break;


        // DMA2 Src Address
        case 0x00C8: case 0x00CA:
            gba_dma_write_src_address_halfword(dma,2,value,address);
            break;
        // DMA2 Dst Address
        case 0x00CC: case 0x00CE:
            gba_dma_write_dst_address_halfword(dma,2,value,address);
            break;
        // DMA2 Count
        case 0x00D0:
            dma->channel[2].count = value & gba_dma_count_mask[2];
            break;
        // DMA2 Control
        case 0x00D2:
            gba_dma_write_control_lsb(dma,2,(value >> 0x00) & 0xFF);
            gba_dma_write_control_msb(dma,2,(value >> 0x08) & 0xFF);
            break;


        // DMA3 Src Address
        case 0x00D4: case 0x00D6:
            gba_dma_write_src_address_halfword(dma,3,value,address);
            break;
        // DMA3 Dst Address
        case 0x00D8: case 0x00DA:
            gba_dma_write_dst_address_halfword(dma,3,value,address);
            break;
        // DMA3 Count
        case 0x00DC:
            dma->channel[3].count = value & gba_dma_count_mask[3];
            break;
        // DMA3 Control
        case 0x00DE:
            gba_dma_write_control_lsb(dma,3,(value >> 0x00) & 0xFF);
            gba_dma_write_control_msb(dma,3,(value >> 0x08) & 0xFF);
            break; 
    }
}

uint16_t gba_dma_read_register_halfword(void* data,uint16_t address){
    gba_dma_t* dma = (gba_dma_t*)data;

    uint16_t value = gba_memory_bus_halfword(&dma->gba->memory,address);

    switch(address){
        // DMA0 Count
        case 0x00B8:
            value = 0x00;
            break;
        // DMA0 Control
        case 0x00BA:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 0) << 0x00) |
                (gba_dma_read_control_msb(dma->channel + 0) << 0x08)
            );
            break;

        // DMA1 Count
        case 0x00C4:
            value = 0x00;
            break;
        // DMA1 Control
        case 0x00C6:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 1) << 0x00) |
                (gba_dma_read_control_msb(dma->channel + 1) << 0x08)
            );
            break;

        // DMA2 Count
        case 0x00D0: value = 0x00; break;
        // DMA2 Control
        case 0x00D2:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 2) << 0x00) |
                (gba_dma_read_control_msb(dma->channel + 2) << 0x08)
            );
            break;

        // DMA3 Count
        case 0x00DC: value = 0x00; break;
        // DMA3 Control
        case 0x00DE:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 3) << 0x00) |
                (gba_dma_read_control_msb(dma->channel + 3) << 0x08)
            );
            break;
    }

    return value;
}


void gba_dma_write_register_word(void* data,uint32_t value,uint16_t address){

    gba_dma_t* dma = (gba_dma_t*)data;

    switch(address){
        // DMA0 Src Address
        case 0x00B0:
            dma->channel[0].src_address = value & gba_dma_src_mask[0];
            break;
        // DMA0 Dst Address
        case 0x00B4:
            dma->channel[0].dst_address = value & gba_dma_dst_mask[0];
            break;
        // DMA0 Count / DMA0 Control
        case 0x00B8:
            dma->channel[0].count = value & gba_dma_count_mask[0];
            gba_dma_write_control_lsb(dma,0,(value >> 0x10) & 0xFF);
            gba_dma_write_control_msb(dma,0,(value >> 0x18) & 0xFF);
            break;


        // DMA1 Src Address
        case 0x00BC:
            dma->channel[1].src_address = value & gba_dma_src_mask[1];
            break;
        // DMA1 Dst Address
        case 0x00C0:
            dma->channel[1].dst_address = value & gba_dma_dst_mask[1];
            break;
        // DMA1 Count / DMA1 Control
        case 0x00C4:
            dma->channel[1].count = value & gba_dma_count_mask[1];
            gba_dma_write_control_lsb(dma,1,(value >> 0x10) & 0xFF);
            gba_dma_write_control_msb(dma,1,(value >> 0x18) & 0xFF);
            break;


        // DMA2 Src Address
        case 0x00C8:
            dma->channel[2].src_address = value & gba_dma_src_mask[2];
            break;
        // DMA2 Dst Address
        case 0x00CC:
            dma->channel[2].dst_address = value & gba_dma_dst_mask[2];
            break;
        // DMA2 Count / DMA2 Control
        case 0x00D0:
            dma->channel[2].count = value & gba_dma_count_mask[2];
            gba_dma_write_control_lsb(dma,2,(value >> 0x10) & 0xFF);
            gba_dma_write_control_msb(dma,2,(value >> 0x18) & 0xFF);
            break;


        // DMA3 Src Address
        case 0x00D4:
            dma->channel[3].src_address = value & gba_dma_src_mask[3];
            break;
        // DMA3 Dst Address
        case 0x00D8:
            dma->channel[3].dst_address = value & gba_dma_dst_mask[3];
            break;
        // DMA3 Count / DMA3 Control
        case 0x00DC:
            dma->channel[3].count = value & gba_dma_count_mask[3];
            gba_dma_write_control_lsb(dma,3,(value >> 0x10) & 0xFF);
            gba_dma_write_control_msb(dma,3,(value >> 0x18) & 0xFF);
            break; 
    }
}

uint32_t gba_dma_read_register_word(void* data,uint16_t address){
    gba_dma_t* dma = (gba_dma_t*)data;

    uint32_t value = gba_memory_bus_word(&dma->gba->memory);

    switch(address){
        // DMA0 Count / DMA0 Control
        case 0x00B8:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 0) << 0x10) |
                (gba_dma_read_control_msb(dma->channel + 0) << 0x18)
            );
            break;

        // DMA1 Count / DMA1 Control
        case 0x00C4:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 1) << 0x10) |
                (gba_dma_read_control_msb(dma->channel + 1) << 0x18)
            );
            break;

        // DMA2 Count / DMA2 Control
        case 0x00D0:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 2) << 0x10) |
                (gba_dma_read_control_msb(dma->channel + 2) << 0x18)
            );
            break;

        // DMA3 Count / DMA3 Control
        case 0x00DC:
            value = (
                (gba_dma_read_control_lsb(dma->channel + 3) << 0x10) |
                (gba_dma_read_control_msb(dma->channel + 3) << 0x18)
            );
            break;
    }

    return value;
}


void gba_dma_reset(gba_dma_t* dma){
    memset(dma->channel,0x00,sizeof(dma->channel));

    dma->running = false;
    dma->pending = 0x00;
}