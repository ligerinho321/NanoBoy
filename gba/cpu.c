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


void gba_cpu_idle_cycle(gba_cpu_t* cpu){
    
    if(!cpu->gba->dma.running && cpu->gba->dma.pending){
        cpu->idle_parallel_cycles += gba_dma_execute(&cpu->gba->dma);
    }

    if(!cpu->idle_parallel_cycles){

        gba_schedule_run(cpu->gba,1);

        gba_prefetch_t* prefetch = &cpu->gba->prefetch;

        if(gba_prefetch_need_clock(prefetch)){
            gba_prefetch_clock(prefetch,1);
        }
    }
    else{
        --cpu->idle_parallel_cycles;
    }

    cpu->pipeline.access = gba_code_access | gba_nonsequential_access;
}


static void gba_cpu_halt_cycle(gba_cpu_t* cpu){

    if(!cpu->gba->dma.running && cpu->gba->dma.pending){
        cpu->idle_parallel_cycles += gba_dma_execute(&cpu->gba->dma);
    }

    if(!cpu->idle_parallel_cycles){
        gba_schedule_run(cpu->gba,1);

        gba_prefetch_t* prefetch = &cpu->gba->prefetch;

        if(gba_prefetch_need_clock(prefetch)){
            gba_prefetch_clock(prefetch,1);
        }
    }
    else{
        --cpu->idle_parallel_cycles;
    }
}


void gba_cpu_write_byte(gba_cpu_t* cpu,uint8_t value,uint32_t address,uint8_t access){
    
    cpu->pipeline.access = gba_code_access | gba_nonsequential_access;

    gba_memory_write_byte(&cpu->gba->memory,value,address,access);
}

uint8_t gba_cpu_read_byte(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    return gba_memory_read_byte(&cpu->gba->memory,address,access);
}

uint32_t gba_cpu_read_signed_byte(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    uint32_t value = gba_memory_read_byte(&cpu->gba->memory,address,access);
    if(value & 0x00000080){
        value |= 0xFFFFFF00;
    }
    return value;
}


void gba_cpu_write_halfword(gba_cpu_t* cpu,uint16_t value,uint32_t address,uint8_t access){
    
    cpu->pipeline.access = gba_code_access | gba_nonsequential_access;

    gba_memory_write_halfword(&cpu->gba->memory,value,address,access);
}

uint16_t gba_cpu_read_halfword(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    return gba_memory_read_halfword(&cpu->gba->memory,address,access);
}

uint32_t gba_cpu_read_halfword_rotate(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    uint32_t value = gba_memory_read_halfword(&cpu->gba->memory,address,access);
    if(address & 1){
        value = (value >> 8) | (value << 24);
    }
    return value;
}

uint32_t gba_cpu_read_signed_halfword(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    uint32_t value = gba_memory_read_halfword(&cpu->gba->memory,address,access);
    if(value & 0x00008000){
        value |= 0xFFFF0000;
    }
    if(address & 1){
        value = (int32_t)value >> 8;
    }
    return value;
}


void gba_cpu_write_word(gba_cpu_t* cpu,uint32_t value,uint32_t address,uint8_t access){

    cpu->pipeline.access = gba_code_access | gba_nonsequential_access;
    
    gba_memory_write_word(&cpu->gba->memory,value,address,access);
}

uint32_t gba_cpu_read_word(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    return gba_memory_read_word(&cpu->gba->memory,address,access);
}

uint32_t gba_cpu_read_word_rotate(gba_cpu_t* cpu,uint32_t address,uint8_t access){
    uint32_t value = gba_memory_read_word(&cpu->gba->memory,address,access);
    uint8_t shift = (address & 3) << 3;
    if(shift){
        value = (value >> shift) | (value << (32 - shift));
    }
    return value;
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

void gba_cpu_reload_pipeline(gba_cpu_t* cpu){
    gba_cpu_pipeline_t* pipeline = &cpu->pipeline;

    pipeline->reload = false;

    if(cpu->cpsr & gba_cpu_thumb_flag){

        cpu->r[15] &= ~1;

        gba_prefetch_force_nonsequential(cpu->gba,cpu->r[15]);

        pipeline->execute.thumb = true;
        pipeline->execute.address = cpu->r[15] + 0;
        pipeline->execute.opcode = gba_cpu_read_halfword(cpu,pipeline->execute.address,gba_nonsequential_access | gba_code_access);

        pipeline->decode.thumb = true;
        pipeline->decode.address = cpu->r[15] + 2;
        pipeline->decode.opcode = gba_cpu_read_halfword(cpu,pipeline->decode.address,gba_sequential_access | gba_code_access);
        
        pipeline->fetch.address = cpu->r[15] + 4;

        cpu->irq_pending = cpu->gba->interrupt.irq_line;

        pipeline->fetch.opcode = gba_cpu_read_halfword(cpu,pipeline->fetch.address,gba_sequential_access | gba_code_access);

        pipeline->access = gba_sequential_access | gba_code_access;
        cpu->r[15] += 4;
    }
    else{
        cpu->r[15] &= ~3;

        gba_prefetch_force_nonsequential(cpu->gba,cpu->r[15]);

        pipeline->execute.thumb = false;
        pipeline->execute.address = cpu->r[15] + 0;
        pipeline->execute.opcode = gba_cpu_read_word(cpu,pipeline->execute.address,gba_nonsequential_access | gba_code_access);

        pipeline->decode.thumb = false;
        pipeline->decode.address = cpu->r[15] + 4;
        pipeline->decode.opcode = gba_cpu_read_word(cpu,pipeline->decode.address,gba_sequential_access | gba_code_access);

        pipeline->fetch.address = cpu->r[15] + 8;

        cpu->irq_pending = cpu->gba->interrupt.irq_line;

        pipeline->fetch.opcode = gba_cpu_read_word(cpu,pipeline->fetch.address,gba_sequential_access | gba_code_access);

        pipeline->access = gba_sequential_access | gba_code_access;
        cpu->r[15] += 8;
    }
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


uint32_t gba_cpu_alu_arithmetic(gba_cpu_t* cpu,uint32_t op1,uint32_t op2,bool carry,bool set_flags){
    uint64_t result64 = (uint64_t)op1 + op2 + carry;
    uint32_t result32 = result64;

    if(set_flags){
        gba_cpu_set_nz_flag(result32);
        gba_cpu_set_flag(gba_cpu_carry_flag,result64 >> 32);
        gba_cpu_set_flag(gba_cpu_overflow_flag,(~(op1 ^ op2) & (op1 ^ result32)) >> 31);
    }

    return result32;
}


uint32_t gba_cpu_lsl(uint32_t value,uint8_t shift,bool* carry){
    if(shift){
        *carry = shift < 33 ? (value & (1 << (32 - shift))) : 0;
        value = shift < 32 ? (value << shift) : 0;
    }
    return value;
}

uint32_t gba_cpu_lsr(uint32_t value,uint8_t shift,bool* carry){
    if(shift){
        *carry = shift < 33 ? (value & (1 << (shift - 1))) : 0;
        value = shift < 32 ? (value >> shift) : 0;
    }
    return value;
}

uint32_t gba_cpu_asr(uint32_t value,uint8_t shift,bool* carry){
    if(shift){
        if(shift < 32){
            *carry = value & (1 << (shift - 1));
            value = (int32_t)value >> shift;
        }
        else{
            *carry = value & (1 << 31);
            value = (int32_t)value >> 31;
        }
    }
    return value;
}

uint32_t gba_cpu_ror(uint32_t value,uint8_t shift,bool* carry){
    if(shift){
        shift &= 31;
        if(shift){
            value = (value >> shift) | (value << (32 - shift));
        }
        *carry = value & (1 << 31);
    }
    return value;
}

uint32_t gba_cpu_rrx(uint32_t value,bool* carry){
    bool carry_in = *carry;
    *carry = value & 1;
    return (value >> 1) | (carry_in << 31);
}


static inline void gba_cpu_irq(gba_cpu_t* cpu){
    cpu->spsr[gba_cpu_irq_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_irq_mode);

    cpu->r[14] = cpu->r[15];

    if(!(cpu->cpsr & gba_cpu_thumb_flag)){
        cpu->r[14] -= 4;
    }

    cpu->cpsr &= ~gba_cpu_thumb_flag;
    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_irq_vector;

    gba_cpu_reload_pipeline(cpu);
}


void gba_cpu_execute(gba_cpu_t* cpu){

    if(cpu->irq_pending && !(cpu->cpsr & gba_cpu_irq_flag)){
        gba_cpu_irq(cpu);
        return;
    }

    // DMA should be executed here because, if it triggers a HALT, it must be executed immediately following the transfer.
    if(!cpu->gba->dma.running && cpu->gba->dma.pending){
        cpu->idle_parallel_cycles += gba_dma_execute(&cpu->gba->dma);
    }

    if(cpu->halted){
        if(cpu->gba->interrupt.pending_irq){
            cpu->halted = false;
            gba_cpu_halt_cycle(cpu);
        }
        gba_cpu_halt_cycle(cpu);
        return;
    }

    gba_cpu_pipeline_t* pipeline = &cpu->pipeline;
    
    if(pipeline->execute.thumb){
        uint32_t i = (pipeline->execute.opcode & 0x0000FF80) >> 7;

        gba_cpu_thumb_table[i](cpu,pipeline->execute.opcode);
    }
    else{
        if(gba_cpu_condition_table[((pipeline->execute.opcode >> 24) & 0xF0) | (cpu->cpsr >> 28)]){

            uint32_t i = ((pipeline->execute.opcode & 0x0FF00000) >> 16) | ((pipeline->execute.opcode & 0x000000F0) >> 4);

            gba_cpu_arm_table[i](cpu,pipeline->execute.opcode);
        }
    }

    if(pipeline->reload){
        gba_cpu_reload_pipeline(cpu);
    }
    else{
        pipeline->execute = pipeline->decode;

        // Segundo a ROM de teste branches.gba a fase de decodifição determina
        // se o opcode buscado vai ser executado como ARM ou THUMB com base na flag T
        pipeline->decode = pipeline->fetch;
        pipeline->decode.thumb = cpu->cpsr & gba_cpu_thumb_flag;

        cpu->irq_pending = cpu->gba->interrupt.irq_line;

        if(cpu->cpsr & gba_cpu_thumb_flag){
            cpu->r[15] += 2;

            pipeline->fetch.address = cpu->r[15];
            pipeline->fetch.opcode = gba_cpu_read_halfword(cpu,pipeline->fetch.address,pipeline->access);
        }
        else{
            cpu->r[15] += 4;

            pipeline->fetch.address = cpu->r[15];
            pipeline->fetch.opcode = gba_cpu_read_word(cpu,pipeline->fetch.address,pipeline->access);
        }

        pipeline->access = gba_code_access | gba_sequential_access;
    }
}


void gba_cpu_reset(gba_cpu_t* cpu){
    cpu->halted = false;

    memset(cpu->r8_r12,0x00,sizeof(cpu->r8_r12));
    memset(cpu->r13,0x00,sizeof(cpu->r13));
    memset(cpu->r14,0x00,sizeof(cpu->r14));
    memset(cpu->spsr,0x00,sizeof(cpu->spsr));
    memset(cpu->r,0x00,sizeof(cpu->r));
    memset(&cpu->pipeline,0x00,sizeof(cpu->pipeline));

    cpu->cpsr = gba_cpu_irq_flag | gba_cpu_fiq_flag | gba_cpu_supervisor_mode;

    cpu->irq_pending = false;

    cpu->idle_parallel_cycles = 0;
}