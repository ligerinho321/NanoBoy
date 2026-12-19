#include "cpu.h"
#include "arm.h"
#include "thumb.h"
#include "gba.h"

const bool gba_cpu_condition_table[256] = {
    0,0,0,0,1,1,1,1,0,0,0,0,1,1,1,1,
    1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,
    0,0,1,1,0,0,1,1,0,0,1,1,0,0,1,1,
    1,1,0,0,1,1,0,0,1,1,0,0,1,1,0,0,
    0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,
    0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,
    1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,
    0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,
    1,1,0,0,1,1,1,1,1,1,0,0,1,1,1,1,
    1,0,1,0,1,0,1,0,0,1,0,1,0,1,0,1,
    0,1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,
    1,0,1,0,0,0,0,0,0,1,0,1,0,0,0,0,
    0,1,0,1,1,1,1,1,1,0,1,0,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

const uint8_t gba_cpu_mode_bank[32] = {
    6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,0,1,4,2,6,6,6,3,6,6,6,5,6,6,6,0
};


void gba_cpu_init(gba_cpu_t* cpu,gba_t* gba){
    cpu->gba = gba;

    gba_init_arm_table();
    gba_init_thumb_table();
}


uint8_t gba_cpu_multiply_cycles(uint32_t multiplier,bool sign){
    uint32_t mask = 0xFFFFFF00;
    uint8_t cycles = 1;
    while(true){
        multiplier &= mask;
        if(!multiplier || (sign && multiplier == mask)) break;
        mask <<= 0x08;
        ++cycles;
    }
    return cycles;
}


static inline __attribute__((always_inline))
void gba_cpu_internal_cycle(gba_cpu_t* cpu){

    if(!cpu->gba->dma.running && cpu->gba->dma.pending){
        cpu->idle_parallel_cycles = gba_dma_execute(&cpu->gba->dma);
    }

    if(!cpu->idle_parallel_cycles){

        gba_add_cycles(cpu->gba,1);

        gba_prefetch_t* prefetch = &cpu->gba->prefetch;

        if(gba_prefetch_need_clock(prefetch)){
            gba_prefetch_clock(prefetch,1);
        }
    }
    else{
        --cpu->idle_parallel_cycles;
    }
}

void gba_cpu_idle_cycle(gba_cpu_t* cpu){
    gba_cpu_internal_cycle(cpu);
    cpu->pipeline.sequential = false;
}

void gba_cpu_multiply_cycle(gba_cpu_t* cpu,uint8_t cycles){
    while(cycles--) gba_cpu_internal_cycle(cpu);
    cpu->pipeline.sequential = false;
}


void gba_cpu_write_byte(gba_cpu_t* cpu,uint8_t value,uint32_t address,bool sequential){
    gba_memory_write_byte(&cpu->gba->memory,value,address,sequential);
    cpu->pipeline.sequential = false;
}

uint8_t gba_cpu_read_byte(gba_cpu_t* cpu,uint32_t address,bool sequential){
    return gba_memory_read_byte(&cpu->gba->memory,address,sequential);
}

uint32_t gba_cpu_read_signed_byte(gba_cpu_t* cpu,uint32_t address,bool sequential){
    uint32_t value = gba_memory_read_byte(&cpu->gba->memory,address,sequential);
    if(value & 0x00000080){
        value |= 0xFFFFFF00;
    }
    return value;
}


void gba_cpu_write_halfword(gba_cpu_t* cpu,uint16_t value,uint32_t address,bool sequential){
    gba_memory_write_halfword(&cpu->gba->memory,value,address,sequential);
    cpu->pipeline.sequential = false;
}

uint16_t gba_cpu_read_halfword(gba_cpu_t* cpu,uint32_t address,bool sequential){
    return gba_memory_read_halfword(&cpu->gba->memory,address,sequential);
}

uint32_t gba_cpu_read_halfword_rotate(gba_cpu_t* cpu,uint32_t address,bool sequential){
    uint32_t value = gba_memory_read_halfword(&cpu->gba->memory,address,sequential);
    if(address & 1){
        value = (value >> 8) | (value << 24);
    }
    return value;
}

uint32_t gba_cpu_read_signed_halfword(gba_cpu_t* cpu,uint32_t address,bool sequential){
    uint32_t value = gba_memory_read_halfword(&cpu->gba->memory,address,sequential);
    if(value & 0x00008000){
        value |= 0xFFFF0000;
    }
    if(address & 1){
        value = (int32_t)value >> 8;
    }
    return value;
}


void gba_cpu_write_word(gba_cpu_t* cpu,uint32_t value,uint32_t address,bool sequential){    
    gba_memory_write_word(&cpu->gba->memory,value,address,sequential);
    cpu->pipeline.sequential = false;
}

uint32_t gba_cpu_read_word(gba_cpu_t* cpu,uint32_t address,bool sequential){
    return gba_memory_read_word(&cpu->gba->memory,address,sequential);
}

uint32_t gba_cpu_read_word_rotate(gba_cpu_t* cpu,uint32_t address,bool sequential){
    uint32_t value = gba_memory_read_word(&cpu->gba->memory,address,sequential);
    uint8_t shift = (address & 3) << 3;
    if(shift){
        value = (value >> shift) | (value << (32 - shift));
    }
    return value;
}


static inline uint16_t gba_cpu_fetch_halfword(gba_cpu_t* cpu,uint32_t address,bool sequential){
    return gba_memory_fetch_halfword(&cpu->gba->memory,address,sequential);
}

static inline uint32_t gba_cpu_fetch_word(gba_cpu_t* cpu,uint32_t address,bool sequential){
    return gba_memory_fetch_word(&cpu->gba->memory,address,sequential);
}


void gba_cpu_set_cpsr(gba_cpu_t* cpu,uint32_t value){
    // TODO: What happens when writing an invalid mode to CPSR?
    
    gba_cpu_set_mode(cpu,value & gba_cpu_mode_flag);

    cpu->cpsr = (value & ~gba_cpu_mode_flag) | (cpu->cpsr & gba_cpu_mode_flag);
}

void gba_cpu_set_mode(gba_cpu_t* cpu,uint8_t new_mode){

    // The hardware keeps bit 4 set, according to the ROM psr.gba
    new_mode |= 0x10;

    uint8_t old_mode = cpu->cpsr & gba_cpu_mode_flag;

    if(new_mode == old_mode) return;

    cpu->cpsr &= ~gba_cpu_mode_flag;
    cpu->cpsr |= new_mode;

    uint8_t old_mode_bank = gba_cpu_mode_bank[old_mode];
    uint8_t new_mode_bank = gba_cpu_mode_bank[new_mode];

    if(old_mode == gba_cpu_fiq_mode){
        for(int i = 0; i < 5; ++i){
            cpu->r8_r12[gba_cpu_fiq_bank][i] = cpu->r[8 + i];
            cpu->r[8 + i] = cpu->r8_r12[gba_cpu_none_bank][i];
        }
    }
    else if(new_mode == gba_cpu_fiq_mode){
        for(int i = 0; i < 5; ++i){
            cpu->r8_r12[gba_cpu_none_bank][i] = cpu->r[8 + i];
            cpu->r[8 + i] = cpu->r8_r12[gba_cpu_fiq_bank][i];
        }
    }

    cpu->r13[old_mode_bank] = cpu->r[13];
    cpu->r[13] = cpu->r13[new_mode_bank];

    cpu->r14[old_mode_bank] = cpu->r[14];
    cpu->r[14] = cpu->r14[new_mode_bank];
}

bool gba_cpu_valid_mode(uint8_t mode){
    if(
        mode == gba_cpu_user_mode ||
        mode == gba_cpu_fiq_mode ||
        mode == gba_cpu_irq_mode ||
        mode == gba_cpu_supervisor_mode ||
        mode == gba_cpu_abort_mode ||
        mode == gba_cpu_undefined_mode ||
        mode == gba_cpu_system_mode
    ){
        return true;
    }
    else{
        return false;
    }
}


static void gba_cpu_irq(gba_cpu_t* cpu){
    cpu->spsr[gba_cpu_irq_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_irq_mode);

    cpu->r[14] = cpu->r[15];

    if(!(cpu->cpsr & gba_cpu_thumb_flag)){
        cpu->r[14] -= 4;
    }

    cpu->cpsr &= ~gba_cpu_thumb_flag;
    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_irq_vector;

    cpu->pipeline.reload = true;
}

static void gba_cpu_halt(gba_cpu_t* cpu){
    if(cpu->gba->interrupt.pending_irq){
        cpu->halted = false;
        int cycles = 2;
        while(cycles--) gba_cpu_internal_cycle(cpu);
    }
    else{
        cpu->idle_parallel_cycles = 0;

        gba_t* gba = cpu->gba;
        gba_prefetch_t* prefetch = &gba->prefetch;
        gba_schedule_t* schedule = &gba->schedule;

        uint64_t next_cycle = gba->next_event_cycle;

        if(gba_prefetch_need_clock(prefetch)){
            gba_prefetch_clock(prefetch,next_cycle - gba->cycle);
        }

        gba_schedule_clock(schedule,next_cycle);
    }
}

static inline void gba_cpu_reload_pipeline(gba_cpu_t* cpu){
    gba_cpu_pipeline_t* pipeline = &cpu->pipeline;

    pipeline->reload = false;

    if(cpu->cpsr & gba_cpu_thumb_flag){

        cpu->r[15] &= ~1;

        gba_prefetch_force_nonsequential(cpu->gba,cpu->r[15]);

        pipeline->execute.address = cpu->r[15] + 0;
        pipeline->execute.opcode = gba_cpu_fetch_halfword(cpu,pipeline->execute.address,false);

        pipeline->decode.address = cpu->r[15] + 2;
        pipeline->decode.opcode = gba_cpu_fetch_halfword(cpu,pipeline->decode.address,true);

        cpu->irq_pending = cpu->gba->interrupt.irq_line;

        pipeline->fetch.address = cpu->r[15] + 4;
        pipeline->fetch.opcode = gba_cpu_fetch_halfword(cpu,pipeline->fetch.address,true);

        pipeline->sequential = true;
        cpu->r[15] += 4;
    }
    else{
        cpu->r[15] &= ~3;

        gba_prefetch_force_nonsequential(cpu->gba,cpu->r[15]);

        pipeline->execute.address = cpu->r[15] + 0;
        pipeline->execute.opcode = gba_cpu_fetch_word(cpu,pipeline->execute.address,false);

        pipeline->decode.address = cpu->r[15] + 4;
        pipeline->decode.opcode = gba_cpu_fetch_word(cpu,pipeline->decode.address,true);

        cpu->irq_pending = cpu->gba->interrupt.irq_line;

        pipeline->fetch.address = cpu->r[15] + 8;
        pipeline->fetch.opcode = gba_cpu_fetch_word(cpu,pipeline->fetch.address,true);

        pipeline->sequential = true;
        cpu->r[15] += 8;
    }
}


void gba_cpu_execute(gba_cpu_t* cpu){

    gba_cpu_pipeline_t* pipeline = &cpu->pipeline;
    
    if(cpu->irq_pending && !(cpu->cpsr & gba_cpu_irq_flag)){
        gba_cpu_irq(cpu);
    }
    else{
        // DMA should be executed here because, if it triggers a HALT, it must be executed immediately following the transfer.
        if(__builtin_expect(!cpu->gba->dma.running && cpu->gba->dma.pending,0)){
            cpu->idle_parallel_cycles = gba_dma_execute(&cpu->gba->dma);
        }

        if(cpu->halted){
            gba_cpu_halt(cpu);
            return;
        }

        if(cpu->cpsr & gba_cpu_thumb_flag){
            uint32_t i = (pipeline->execute.opcode & 0x0000FFC0) >> 6;

            gba_cpu_thumb_table[i](cpu,pipeline->execute.opcode);
        }
        else{
            if(gba_cpu_condition_table[((pipeline->execute.opcode >> 24) & 0xF0) | (cpu->cpsr >> 28)]){

                uint32_t i = ((pipeline->execute.opcode & 0x0FF00000) >> 16) | ((pipeline->execute.opcode & 0x000000F0) >> 4);

                gba_cpu_arm_table[i](cpu,pipeline->execute.opcode);
            }
        }
    }

    if(pipeline->reload){
        gba_cpu_reload_pipeline(cpu);
    }
    else{
        pipeline->execute = pipeline->decode;
        pipeline->decode = pipeline->fetch;

        cpu->irq_pending = cpu->gba->interrupt.irq_line;

        if(cpu->cpsr & gba_cpu_thumb_flag){
            cpu->r[15] += 2;

            pipeline->fetch.address = cpu->r[15];
            pipeline->fetch.opcode = gba_cpu_fetch_halfword(cpu,pipeline->fetch.address,pipeline->sequential);
        }
        else{
            cpu->r[15] += 4;

            pipeline->fetch.address = cpu->r[15];
            pipeline->fetch.opcode = gba_cpu_fetch_word(cpu,pipeline->fetch.address,pipeline->sequential);
        }

        pipeline->sequential = true;
    }
}


void gba_cpu_reset(gba_cpu_t* cpu){
    memset(cpu->r8_r12,0x00,sizeof(cpu->r8_r12));
    memset(cpu->r13,0x00,sizeof(cpu->r13));
    memset(cpu->r14,0x00,sizeof(cpu->r14));
    memset(cpu->spsr,0x00,sizeof(cpu->spsr));
    memset(cpu->r,0x00,sizeof(cpu->r));
    memset(&cpu->pipeline,0x00,sizeof(cpu->pipeline));

    cpu->cpsr = gba_cpu_irq_flag | gba_cpu_fiq_flag | gba_cpu_supervisor_mode;

    cpu->halted = false;
    cpu->irq_pending = false;
    cpu->idle_parallel_cycles = 0;

    gba_cpu_pipeline_t* pipeline = &cpu->pipeline;

    pipeline->execute.address = 0;
    pipeline->execute.opcode = gba_cpu_fetch_word(cpu,pipeline->execute.address,false);

    pipeline->decode.address = 4;
    pipeline->decode.opcode = gba_cpu_fetch_word(cpu,pipeline->decode.address,true);

    pipeline->fetch.address = 8;
    pipeline->fetch.opcode = gba_cpu_fetch_word(cpu,pipeline->fetch.address,true);

    pipeline->sequential = true;
    cpu->r[15] = 8;
}