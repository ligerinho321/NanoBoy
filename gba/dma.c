#include "dma.h"
#include "gba.h"

#define gba_dma_address_in_rom(address) (address >= 0x08000000 && address < 0x0E000000)


void gba_dma_init(gba_dma_t* dma,gba_t* gba){
    dma->gba = gba;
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

        gba_schedule_add(dma->gba,gba_event_dma0_pending + index,dma->gba->cycle + delay);
    }
}

void gba_dma_trigger(gba_dma_t* dma,uint8_t trigger){
    for(uint8_t i = 0; i < 4; ++i){
        gba_dma_trigger_channel(dma,i,trigger);
    }
}


static inline void gba_dma_idle_cycle(gba_dma_t* dma){
    gba_schedule_run(dma->gba,1);
    gba_prefetch_clock(&dma->gba->prefetch,1);
}


static int gba_dma_pending_index(gba_dma_t* dma){
    for(int i = 0; i < 4; ++i){
        gba_dma_channel_t* ch = dma->channel + i;
        if(ch->pending) return i;
    }
    return -1;
}


uint64_t gba_dma_execute(gba_dma_t* dma){
    if(dma->running || dma->gba->memory.bus_locked) return 0;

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

    uint32_t src_offset = width;
    uint32_t dst_offset = width;

    switch(control->src){
        case gba_dma_increment_addressing:  src_offset *= 1;  break;
        case gba_dma_decrement_addressing:  src_offset *= -1; break;
        case gba_dma_fixed_addressing:      src_offset *= 0;  break;
        case gba_dma_prohibited_addressing: src_offset *= 0;  break;
    }

    switch(dst_addressing){
        case gba_dma_increment_addressing:        dst_offset *= 1;  break;
        case gba_dma_decrement_addressing:        dst_offset *= -1; break;
        case gba_dma_fixed_addressing:            dst_offset *= 0;  break;
        case gba_dma_increment_reload_addressing: dst_offset *= 1;  break;
    }

    if(word){
        channel->latch_src_address &= ~0x03;
        channel->latch_dst_address &= ~0x03;
    }
    else{
        channel->latch_src_address &= ~0x01;
        channel->latch_dst_address &= ~0x01;
    }

    uint32_t src_address_mask = (index == 0) ? 0x07FFFFFF : 0x0FFFFFFF;
    uint32_t dst_address_mask = (index == 3) ? 0x0FFFFFFF : 0x07FFFFFF;

    uint8_t src_access = gba_dma_access | gba_nonsequential_access;
    uint8_t dst_access = gba_dma_access | gba_nonsequential_access;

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
                    src_access &= ~gba_sequential_access;
                }
                src_in_rom = true;
            }
            else{
                src_in_rom = false;
                src_access &= ~gba_sequential_access;
            }
        }
        if(dst_in_rom != gba_dma_address_in_rom(channel->latch_dst_address)){
            if(!dst_in_rom){
                if(!use_rom_address){
                    use_rom_address = true;
                    rom_address = channel->latch_dst_address;
                    dst_access &= ~gba_sequential_access;
                }
                else{
                    dst_access |= gba_sequential_access;
                }
                dst_in_rom = true;
            }
            else{
                dst_in_rom = false;
                dst_access = ~gba_sequential_access;
            }
        }

        uint32_t src_address = src_in_rom ? rom_address : channel->latch_src_address;
        uint32_t dst_address = dst_in_rom ? rom_address : channel->latch_dst_address;

        uint32_t value = 0x00;

        if(src_address >= 0x02000000){
            if(word){
                value = gba_memory_read_word(memory,src_address,src_access);
                channel->bus = value;
            }
            else{
                value = gba_memory_read_halfword(memory,src_address,src_access);
                channel->bus = (value << 0x10) | value;
            }
        }
        else{
            gba_memory_access(memory,1);
            if(word){
                value = channel->bus;
            }
            else{
                value = (channel->bus >> ((dst_address & 0x02) ? 0x10 : 0x00)) & 0xFFFF;
            }
        }

        if(word){
            gba_memory_write_word(memory,value,dst_address,dst_access);
        }
        else{
            gba_memory_write_halfword(memory,value,dst_address,dst_access);
        }

        if(src_in_rom && (channel->latch_src_address & 0x1FFFF) == boundary){
            src_access &= ~gba_sequential_access;
        }
        else{
            src_access |= gba_sequential_access;
        }

        if(!src_in_rom && dst_in_rom && (channel->latch_dst_address & 0x1FFFF) == boundary){
            dst_access &= ~gba_sequential_access;
        }
        else{
            dst_access |= gba_sequential_access;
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
            gba_dma_channel_t* ch = dma->channel + i;

            if(ch->pending){
                gba_dma_execute_channel(dma,i);
                
                src_in_rom = false;
                dst_in_rom = false;
                use_rom_address = false;
            }
        }
    }

    channel->pending = false;

    // Segundo a ROM de teste dma_repeat_immediate.gba o repeat é ignorado sé o DMA for do tipo Immediately
    if(
        !channel->control.repeat ||
        (channel->control.trigger == gba_dma_immediately_trigger) ||
        (index == 3 && control->trigger == gba_dma_video_capture_trigger && dma->gba->ppu.scanline >= gba_vblank_start_scanline + 1)
    ){
        channel->control.enabled = false;
    }
    else{
        channel->latch_count = channel->count.v;

        if(channel->control.dst == gba_dma_increment_reload_addressing){
            channel->latch_dst_address = channel->dst_address.v;
        }
    }

    if(channel->control.irq_enabled){
        gba_interrupt_request(dma->gba,gba_interrupt_dma0_flag << index,1);
    }

    // Após a transferencia a proxima busca por opcode deve ser N-Sequential (force-nseq-access.gba)
    dma->gba->cpu.pipeline.access &= ~gba_sequential_access;
}


static inline void gba_dma_write_control_lsb(gba_dma_t* dma,uint8_t index,uint8_t value){
    gba_dma_control_t* control = &dma->channel[index].control;

    control->dst = (value >> 0x05) & 0x03;
    control->src = (control->src & 0x02) | ((value >> 0x07) & 0x01);
}

static inline void gba_dma_write_control_msb(gba_dma_t* dma,uint8_t index,uint8_t value){
    gba_dma_channel_t* channel = dma->channel + index;
    gba_dma_control_t* control = &channel->control;

    control->src = ((value & 0x01) << 0x01) | (control->src & 0x01);
    control->repeat = (value & 0x02) != 0x00;
    control->word = (value & 0x04) != 0x00;
    control->drq = (value & 0x08) != 0x00;
    control->trigger = (value >> 0x04) & 0x03;
    control->irq_enabled = (value & 0x40) != 0x00;

    bool enabled = (value & 0x80) != 0x00;

    if(!control->enabled && enabled){
        
        control->enabled = true;

        channel->latch_src_address = channel->src_address.v;
        channel->latch_dst_address = channel->dst_address.v;
        channel->latch_count = channel->count.v;

        gba_dma_trigger_channel(dma,index,gba_dma_immediately_trigger);
    }
    else{
        control->enabled = enabled;
    }
}


static inline uint8_t gba_dma_read_control_lsb(gba_dma_channel_t* channel){
    gba_dma_control_t* control = &channel->control;
    return (
        ((control->src & 0x01) << 0x07) |
        (control->dst << 0x05)
    );
}

static inline uint8_t gba_dma_read_control_msb(gba_dma_channel_t* channel){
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


void gba_dma_write_register_raw(gba_dma_t* dma,uint8_t value,uint32_t address){

    switch(address){
        // DMA0 Src Address
        case 0x040000B0: dma->channel[0].src_address.b[0] = value; break;
        case 0x040000B1: dma->channel[0].src_address.b[1] = value; break;
        case 0x040000B2: dma->channel[0].src_address.b[2] = value; break;
        case 0x040000B3: dma->channel[0].src_address.b[3] = value & 0x07; break;
        // DMA0 Dst Address
        case 0x040000B4: dma->channel[0].dst_address.b[0] = value; break;
        case 0x040000B5: dma->channel[0].dst_address.b[1] = value; break;
        case 0x040000B6: dma->channel[0].dst_address.b[2] = value; break;
        case 0x040000B7: dma->channel[0].dst_address.b[3] = value & 0x07; break;
        // DMA0 Count
        case 0x040000B8: dma->channel[0].count.b[0] = value; break;
        case 0x040000B9: dma->channel[0].count.b[1] = value & 0x3F; break;
        // DMA0 Control
        case 0x040000BA: gba_dma_write_control_lsb(dma,0,value); break;
        case 0x040000BB: gba_dma_write_control_msb(dma,0,value & ~0x08); break;

        // DMA1 Src Address
        case 0x040000BC: dma->channel[1].src_address.b[0] = value; break;
        case 0x040000BD: dma->channel[1].src_address.b[1] = value; break;
        case 0x040000BE: dma->channel[1].src_address.b[2] = value; break;
        case 0x040000BF: dma->channel[1].src_address.b[3] = value & 0x0F; break;
        // DMA1 Dst Address
        case 0x040000C0: dma->channel[1].dst_address.b[0] = value; break;
        case 0x040000C1: dma->channel[1].dst_address.b[1] = value; break;
        case 0x040000C2: dma->channel[1].dst_address.b[2] = value; break;
        case 0x040000C3: dma->channel[1].dst_address.b[3] = value & 0x07; break;
        // DMA1 Count
        case 0x040000C4: dma->channel[1].count.b[0] = value; break;
        case 0x040000C5: dma->channel[1].count.b[1] = value & 0x3F; break;
        // DMA1 Control
        case 0x040000C6: gba_dma_write_control_lsb(dma,1,value); break;
        case 0x040000C7: gba_dma_write_control_msb(dma,1,value & ~0x08); break;

        // DMA2 Src Address
        case 0x040000C8: dma->channel[2].src_address.b[0] = value; break;
        case 0x040000C9: dma->channel[2].src_address.b[1] = value; break;
        case 0x040000CA: dma->channel[2].src_address.b[2] = value; break;
        case 0x040000CB: dma->channel[2].src_address.b[3] = value & 0x0F; break;
        // DMA2 Dst Address
        case 0x040000CC: dma->channel[2].dst_address.b[0] = value; break;
        case 0x040000CD: dma->channel[2].dst_address.b[1] = value; break;
        case 0x040000CE: dma->channel[2].dst_address.b[2] = value; break;
        case 0x040000CF: dma->channel[2].dst_address.b[3] = value & 0x07; break;
        // DMA2 Count
        case 0x040000D0: dma->channel[2].count.b[0] = value; break;
        case 0x040000D1: dma->channel[2].count.b[1] = value & 0x3F; break;
        // DMA2 Control
        case 0x040000D2: gba_dma_write_control_lsb(dma,2,value); break;
        case 0x040000D3: gba_dma_write_control_msb(dma,2,value & ~0x08); break;

        // DMA3 Src Address
        case 0x040000D4: dma->channel[3].src_address.b[0] = value; break;
        case 0x040000D5: dma->channel[3].src_address.b[1] = value; break;
        case 0x040000D6: dma->channel[3].src_address.b[2] = value; break;
        case 0x040000D7: dma->channel[3].src_address.b[3] = value & 0x0F; break;
        // DMA3 Dst Address
        case 0x040000D8: dma->channel[3].dst_address.b[0] = value; break;
        case 0x040000D9: dma->channel[3].dst_address.b[1] = value; break;
        case 0x040000DA: dma->channel[3].dst_address.b[2] = value; break;
        case 0x040000DB: dma->channel[3].dst_address.b[3] = value & 0x0F; break;
        // DMA3 Count
        case 0x040000DC: dma->channel[3].count.b[0] = value; break;
        case 0x040000DD: dma->channel[3].count.b[1] = value; break;
        // DMA3 Control
        case 0x040000DE: gba_dma_write_control_lsb(dma,3,value); break;
        case 0x040000DF: gba_dma_write_control_msb(dma,3,value); break;
    }
}

uint8_t gba_dma_read_register_raw(gba_dma_t* dma,uint32_t address){

    uint8_t value = dma->gba->memory.bus.b[address & 0x03];

    switch(address){
        // DMA0 Count
        case 0x040000B8: value = 0x00; break;
        case 0x040000B9: value = 0x00; break;
        // DMA0 Control
        case 0x040000BA: value = gba_dma_read_control_lsb(dma->channel + 0); break;
        case 0x040000BB: value = gba_dma_read_control_msb(dma->channel + 0); break;

        // DMA1 Count
        case 0x040000C4: value = 0x00; break;
        case 0x040000C5: value = 0x00; break;
        // DMA1 Control
        case 0x040000C6: value = gba_dma_read_control_lsb(dma->channel + 1); break;
        case 0x040000C7: value = gba_dma_read_control_msb(dma->channel + 1); break;

        // DMA2 Count
        case 0x040000D0: value = 0x00; break;
        case 0x040000D1: value = 0x00; break;
        // DMA2 Control
        case 0x040000D2: value = gba_dma_read_control_lsb(dma->channel + 2); break;
        case 0x040000D3: value = gba_dma_read_control_msb(dma->channel + 2); break;

        // DMA3 Count
        case 0x040000DC: value = 0x00; break;
        case 0x040000DD: value = 0x00; break;
        // DMA3 Control
        case 0x040000DE: value = gba_dma_read_control_lsb(dma->channel + 3); break;
        case 0x040000DF: value = gba_dma_read_control_msb(dma->channel + 3); break;
    }

    return value;
}


void gba_dma_reset(gba_dma_t* dma){
    memset(dma->channel,0x00,sizeof(dma->channel));

    dma->running = false;
}