#include "arm.h"
#include "cpu.h"
#include "gba.h"
#include "multiplication.h"

gba_cpu_arm_callback_t gba_cpu_arm_table[4096] = {NULL};
uint8_t gba_arm_category[4096] = {0};


void gba_init_arm_table(){

    for(int i = 0; i < 4096; ++i){
        gba_cpu_arm_table[i] = gba_cpu_arm_undefined;
        gba_arm_category[i] = gba_arm_undefined;
    }
    
    // Data Processing
    // ----_00xx_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0x3FF; ++i){
        gba_cpu_arm_table[i] = gba_cpu_arm_data_processing;
        gba_arm_category[i] = gba_arm_data_processing;
    }

    // Undefined
    // ----_000x_xxxx_----_----_----_1xx1_----
    for(int i = 0; i <= 0x7F; ++i){
        int index = ((i & 0x7C) << 0x02) | 0x08 | ((i & 0x03) << 0x01) | 0x01;
        gba_cpu_arm_table[index] = gba_cpu_arm_undefined;
        gba_arm_category[index] = gba_arm_undefined;
    }

    // Undefined (TST,TEQ,CMP,CMN !S)
    // ----_00x1_0xx0_----_----_----_xxxx_----
    for(int i = 0; i <= 0x7F; ++i){
        int index = ((i & 0x40) << 0x03) | 0x100 | ((i & 0x30) << 0x01) | (i & 0x0F);
        gba_cpu_arm_table[index] = gba_cpu_arm_undefined;
        gba_arm_category[index] = gba_arm_undefined;
    }

    // MRS
    // ----_0001_0x00_----_----_----_0000_----
    gba_cpu_arm_table[0x100] = gba_cpu_arm_mrs;
    gba_arm_category[0x100] = gba_arm_mrs;

    gba_cpu_arm_table[0x140] = gba_cpu_arm_mrs;
    gba_arm_category[0x140] = gba_arm_mrs;


    // MSR Register
    // ----_0001_0x10_----_----_----_0000_----
    gba_cpu_arm_table[0x120] = gba_cpu_arm_msr;
    gba_arm_category[0x120] = gba_arm_msr;

    gba_cpu_arm_table[0x160] = gba_cpu_arm_msr;
    gba_arm_category[0x160] = gba_arm_msr;


    // MSR Immediate
    // ----_0011_0x10_----_----_----_xxxx_----
    for(int i = 0; i <= 0x1F; ++i){
        int index = 0x320 | ((i & 0x10) << 0x02) | (i & 0x0F);
        gba_cpu_arm_table[index] = gba_cpu_arm_msr;
        gba_arm_category[index] = gba_arm_msr;
    }

    // Multiply
    // ----_0000_0xxx_----_----_----_1001_----
    for(int i = 0; i <= 0x07; ++i){
        int index = (i << 0x04) | 0x09;
        gba_cpu_arm_table[index] = gba_cpu_arm_multiply;
        gba_arm_category[index] = gba_arm_multiply;
    }
    
    //Multiply Long
    // ----_0000_1xxx_----_----_----_1001_----
    for(int i = 0; i <= 0x07; ++i){
        int index = 0x80 | (i << 0x04) | 0x09;
        gba_cpu_arm_table[index] = gba_cpu_arm_multiply_long;
        gba_arm_category[index] = gba_arm_multiply_long;
    }

    // Single Data Swap
    // ----_0001_xxxx_----_----_----_1001_----
    for(int i = 0; i <= 15; ++i){
        int index = 0x109 | (i << 0x04);
        gba_cpu_arm_table[index] = gba_cpu_arm_single_data_swap;
        gba_arm_category[index] = gba_arm_single_data_swap;
    }

    // Branch Exchange
    // ----_0001_0xx0_----_----_----_0xx1_----
    for(int i = 0; i <= 15; ++i){
        int index = 0x101 | ((i & 0x0C) << 0x03) | ((i & 0x03) << 0x01);
        gba_cpu_arm_table[index] = gba_cpu_arm_branch_exchange;
        gba_arm_category[index] = gba_arm_branch_exchange;
    }


    // Halfword Data Transfer S = 0 H = 1
    // ----_000x_xxxx_----_----_----_1011_----
    for(int i = 0; i <= 0x1F; ++i){
        int index = (i << 4) | 0x0B;
        gba_cpu_arm_table[index] = gba_cpu_arm_halfword_data_transfer;
        gba_arm_category[index] = gba_arm_halfword_data_transfer;
    }
    // Halfword Data Transfer S = 1 H = 0
    // ----_000x_xxxx_----_----_----_1101_----
    for(int i = 0; i <= 0x1F; ++i){
        int index = (i << 4) | 0x0D;
        gba_cpu_arm_table[index] = gba_cpu_arm_halfword_data_transfer;
        gba_arm_category[index] = gba_arm_halfword_data_transfer;
    }
    // Halfword Data Transfer S = 1 H = 1
    // ----_000x_xxxx_----_----_----_1111_----
    for(int i = 0; i <= 0x1F; ++i){
        int index = (i << 4) | 0x0F;
        gba_cpu_arm_table[index] = gba_cpu_arm_halfword_data_transfer;
        gba_arm_category[index] = gba_arm_halfword_data_transfer;
    }


    //Single Data Transfer Immediate
    // ----_010x_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0x1FF; ++i){
        int index = 0x400 | i;
        gba_cpu_arm_table[index] = gba_cpu_arm_single_data_transfer;
        gba_arm_category[index] = gba_arm_single_data_transfer;
    }
    //Single Data Transfer Register
    // ----_011x_xxxx_----_----_----_xxx0_----
    for(int i = 0; i <= 0xFF; ++i){
        int index = 0x600 | (i << 0x01);
        gba_cpu_arm_table[index] = gba_cpu_arm_single_data_transfer;
        gba_arm_category[index] = gba_arm_single_data_transfer;
    }

    // Block Data Transfer
    // ----_100x_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0x1FF; ++i){
        int index = 0x800 | i;
        gba_cpu_arm_table[index] = gba_cpu_arm_block_data_transfer;
        gba_arm_category[index] = gba_arm_block_data_transfer;
    }

    // Branch and Branch Link
    // ----_101x_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0x1FF; ++i){
        int index = 0xA00 | i;
        gba_cpu_arm_table[index] = gba_cpu_arm_branch_and_branch_link;
        gba_arm_category[index] = gba_arm_branch_and_branch_link;
    }

    // SWI
    // ----_1111_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0xFF; ++i){
        int index = 0xF00 | i;
        gba_cpu_arm_table[index] = gba_cpu_arm_swi;
        gba_arm_category[index] = gba_arm_swi;
    }
}


void gba_cpu_arm_data_processing(gba_cpu_t* cpu,uint32_t opcode){
    bool immediate = opcode & (1 << 25);
    uint8_t operation = (opcode >> 21) & 15;
    bool set_flags = opcode & (1 << 20);

    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    
    uint32_t op1 = cpu->r[rn];
    uint32_t op2 = 0;

    bool carry = cpu->cpsr & gba_cpu_carry_flag;

    if(immediate){
        uint32_t shift = (opcode >> 7) & 30;

        op2 = opcode & 255;

        if(shift){
            op2 = (op2 >> shift) | (op2 << (32 - shift));
            carry = op2 & (1 << 31);
        }
    }
    else{
        uint8_t rm = opcode & 15;

        op2 = cpu->r[rm];

        bool shift_register = opcode & 16;

        uint8_t shift_type = (opcode >> 5) & 3;

        uint8_t shift = 0x00;

        if(shift_register){
            uint8_t rs = (opcode >> 8) & 15;
            shift = cpu->r[rs];

            gba_cpu_idle_cycle(cpu);

            if(rn == 15){
                op1 += 4;
            }
            if(rm == 15){
                op2 += 4;
            }
        }
        else{
            shift = (opcode >> 7) & 31;
        }
        
        switch(shift_type){
            case gba_cpu_logical_shift_left:
                op2 = gba_cpu_lsl(op2,shift,&carry);
                break;
            case gba_cpu_logical_shift_right:
                op2 = gba_cpu_lsr(op2,(!shift_register && !shift) ? 32 : shift,&carry);
                break;
            case gba_cpu_arithmetic_shift_right:
                op2 = gba_cpu_asr(op2,(!shift_register && !shift) ? 32 : shift,&carry);
                break;
            case gba_cpu_rotate_shift_right:
                op2 = (!shift_register && !shift) ? gba_cpu_rrx(op2,&carry) : gba_cpu_ror(op2,shift,&carry);
                break;
        }
    }

    switch(operation){
        case gba_cpu_and_operation:{
            uint32_t result = op1 & op2;
            if(set_flags){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_eor_operation:{
            uint32_t result = op1 ^ op2;
            if(set_flags){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_sub_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(cpu,op1,~op2,1,set_flags);
            break;
        }
        case gba_cpu_rsb_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(cpu,op2,~op1,1,set_flags);
            break;
        }
        case gba_cpu_add_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(cpu,op1,op2,0,set_flags);
            break;
        }
        case gba_cpu_adc_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(cpu,op1,op2,cpu->cpsr & gba_cpu_carry_flag,set_flags);
            break;
        }
        case gba_cpu_sbc_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(cpu,op1,~op2,cpu->cpsr & gba_cpu_carry_flag,set_flags);
            break;
        }
        case gba_cpu_rsc_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(cpu,op2,~op1,cpu->cpsr & gba_cpu_carry_flag,set_flags);
            break;
        }
        case gba_cpu_tst_operation:{
            uint32_t result = op1 & op2;
            gba_cpu_set_logical_flag(result,carry);
            break;
        }
        case gba_cpu_teq_operation:{
            uint32_t result = op1 ^ op2;
            gba_cpu_set_logical_flag(result,carry);
            break;
        }
        case gba_cpu_cmp_operation:{
            gba_cpu_alu_arithmetic(cpu,op1,~op2,1,true);
            break;
        }
        case gba_cpu_cmn_operation:{
            gba_cpu_alu_arithmetic(cpu,op1,op2,0,true);
            break;
        }
        case gba_cpu_orr_operation:{
            uint32_t result = op1 | op2;
            if(set_flags){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_mov_operation:{
            if(set_flags){
                gba_cpu_set_logical_flag(op2,carry);
            }
            cpu->r[rd] = op2;
            break;
        }
        case gba_cpu_bic_operation:{
            uint32_t result = op1 & ~op2;
            if(set_flags){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_mvn_operation:{
            uint32_t result = ~op2;
            if(set_flags){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
    }

    if(rd == 15){
        uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;

        if(set_flags && mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
            gba_cpu_set_cpsr(cpu,cpu->spsr[gba_cpu_mode_bank[mode]]);
        }

        if(operation < gba_cpu_tst_operation || operation > gba_cpu_cmn_operation){
            cpu->pipeline.reload = true;
        }
    }
}


void gba_cpu_arm_msr(gba_cpu_t* cpu,uint32_t opcode){
    bool immediate = opcode & (1 << 25);
    bool is_spsr = opcode & (1 << 22);

    uint32_t mask = 0;

    //Flags
    if(opcode & (1 << 19)) mask |= 0xF0000000;
    //Control
    if(opcode & (1 << 16)) mask |= 0x000000FF;

    uint32_t value = 0;

    if(immediate){
        uint8_t shift = (opcode >> 7) & 30;

        value = opcode & 255;

        if(shift){
            value = (value >> shift) | (value << (32 - shift));
        }
    }
    else{
        // R15 cannot be used as the source register.
        uint8_t rm = opcode & 15;
        value = cpu->r[rm];
    }

    uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;

    // Since there is no SPSR for User/System modes, nothing is done according to the ROM psr.gba
    if(is_spsr){
        if(mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
            uint8_t mode_bank = gba_cpu_mode_bank[mode];

            cpu->spsr[mode_bank] = (value & mask) | (cpu->spsr[mode_bank] & ~mask) | 0x10;
        }
    }
    else{
        // In user mode, the CPSR control bits cannot be modified.
        if(mode == gba_cpu_user_mode){
            mask &= ~0x000000FF;
        }
        
        gba_cpu_set_cpsr(cpu,(value & mask) | (cpu->cpsr & ~mask));
    }
}

void gba_cpu_arm_mrs(gba_cpu_t* cpu,uint32_t opcode){
    bool is_spsr = opcode & (1 << 22);

    // R15 cannot be used as the destination register.
    uint8_t rd = (opcode >> 12) & 15;

    uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;

    // Since there is no SPSR for User/System modes, the CPSR is written to Rd, in accordance with the psr.gba ROM
    if(is_spsr && mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
        cpu->r[rd] = cpu->spsr[gba_cpu_mode_bank[mode]];
    }
    else{
        cpu->r[rd] = cpu->cpsr;
    }

    if(rd == 15){
        cpu->pipeline.reload = true;
    }
}


void gba_cpu_arm_multiply(gba_cpu_t* cpu,uint32_t opcode){
    bool accumulate = opcode & (1 << 21);
    bool set_flags = opcode & (1 << 20);

    // Rd may not be same as Rm
    // Rd,Rn,Rs,Rm may not be R15
    uint8_t rd = (opcode >> 16) & 15;
    uint8_t rn = (opcode >> 12) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;

    gba_multi_output_t output = {0};

    if(accumulate){
        gba_cpu_idle_cycle(cpu);
        output = gba_mula(cpu->r[rm],cpu->r[rs],cpu->r[rn]);
    }
    else{
        output = gba_mul(cpu->r[rm],cpu->r[rs]);
    }

    while(output.cycles--) gba_cpu_idle_cycle(cpu);

    if(set_flags){
        gba_cpu_set_flag(gba_cpu_zero_flag,!output.result);
        gba_cpu_set_flag(gba_cpu_negative_flag,gba_bit(output.result,31));
        gba_cpu_set_flag(gba_cpu_carry_flag,output.carry);
    }

    if(rd != 15){
        cpu->r[rd] = output.result;
    }
}

void gba_cpu_arm_multiply_long(gba_cpu_t* cpu,uint32_t opcode){
    bool sign = opcode & (1 << 22);
    bool accumulate = opcode & (1 << 21);
    bool set_flags = opcode & (1 << 20);

    // R15 must not be used as an operand or as a destination register
    // RdHi, RdLo, and Rm must all specify different registers
    uint8_t rdhi = (opcode >> 16) & 15;
    uint8_t rdlo = (opcode >> 12) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;
    
    gba_multi_output_t output = {0};

    gba_cpu_idle_cycle(cpu);

    if(accumulate){
        gba_cpu_idle_cycle(cpu);

        if(sign){
            output = gba_smlal(cpu->r[rm],cpu->r[rs],cpu->r[rdlo],cpu->r[rdhi]);
        }
        else{
            output = gba_umlal(cpu->r[rm],cpu->r[rs],cpu->r[rdlo],cpu->r[rdhi]);
        }
    }
    else{
        if(sign){
            output = gba_smull(cpu->r[rm],cpu->r[rs]);
        }
        else{
            output = gba_umull(cpu->r[rm],cpu->r[rs]);
        }
    }

    while(output.cycles--) gba_cpu_idle_cycle(cpu);

    if(set_flags){
        gba_cpu_set_flag(gba_cpu_zero_flag,!output.result);
        gba_cpu_set_flag(gba_cpu_negative_flag,gba_bit(output.result,63));
        gba_cpu_set_flag(gba_cpu_carry_flag,output.carry);
    }

    if(rdlo != 15){
        cpu->r[rdlo] = output.result;
    }
    if(rdhi != 15){
        cpu->r[rdhi] = output.result >> 32;
    }
}


void gba_cpu_arm_single_data_swap(gba_cpu_t* cpu,uint32_t opcode){
    // Do not use R15 as an operand (Rn, Rd or Rm) in a SWP instruction
    bool byte = opcode & (1 << 22);
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    uint8_t rm = opcode & 15;

    uint32_t address = cpu->r[rn];
    uint32_t read = 0x00;
    uint32_t write = cpu->r[rm] + (rm == 15 ? 4 : 0);

    cpu->gba->memory.bus_locked = true;

    if(byte){
        read = gba_cpu_read_byte(cpu,address,gba_nonsequential_access);

        gba_cpu_write_byte(cpu,write,address,gba_nonsequential_access);
    }
    else{
        read = gba_cpu_read_word_rotate(cpu,address,gba_nonsequential_access);

        gba_cpu_write_word(cpu,write,address,gba_nonsequential_access);
    }

    cpu->gba->memory.bus_locked = false;

    gba_cpu_idle_cycle(cpu);

    cpu->r[rd] = read;

    if(rd == 15){
        cpu->pipeline.reload = true;
    }
}

void gba_cpu_arm_single_data_transfer(gba_cpu_t* cpu,uint32_t opcode){
    bool offset_register = opcode & (1 << 25);
    bool pre = opcode & (1 << 24);
    bool add_offset = opcode & (1 << 23);
    bool byte = opcode & (1 << 22);
    bool write_back = opcode & (1 << 21);
    bool load = opcode & (1 << 20);

    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;

    uint32_t offset = 0;

    if(offset_register){
        // R15 must not be specified as the register offset (Rm)
        uint8_t rm = opcode & 15;
        offset = cpu->r[rm];

        uint8_t shift_type = (opcode >> 5) & 3;

        uint8_t shift = (opcode >> 7) & 31;

        bool carry = cpu->cpsr & gba_cpu_carry_flag;

        switch(shift_type){
            case gba_cpu_logical_shift_left:
                offset = gba_cpu_lsl(offset,shift,&carry);
                break;
            case gba_cpu_logical_shift_right:
                offset = gba_cpu_lsr(offset,!shift ? 32 : shift,&carry);
                break;
            case gba_cpu_arithmetic_shift_right:
                offset = gba_cpu_asr(offset,!shift ? 32 : shift,&carry);
                break;
            case gba_cpu_rotate_shift_right:
                offset = !shift ? gba_cpu_rrx(offset,&carry) : gba_cpu_ror(offset,shift,&carry);
                break;
        }
    }
    else{
        offset = opcode & 0x00000FFF;
    }

    // When using R15 as the base register you must remember it contains an address 8 bytes on
    // from the address of the current instruction
    uint32_t address = cpu->r[rn];

    if(!add_offset) offset = -offset;

    if(pre) address += offset;

    // LDR
    if(load){
        uint32_t value = 0;

        if(byte){
            value = gba_cpu_read_byte(cpu,address,gba_nonsequential_access);
        }
        else{
            value = gba_cpu_read_word_rotate(cpu,address,gba_nonsequential_access);
        }

        gba_cpu_idle_cycle(cpu);

        if(write_back || !pre){
            cpu->r[rn] += offset;
        }

        cpu->r[rd] = value;
    }
    // STR
    else{
        // When R15 is the source register (Rd) of a register store (STR) instruction, the stored
        // value will be address of the instruction plus 12.
        uint32_t value = cpu->r[rd] + (rd == 15 ? 4 : 0);

        if(byte){
            gba_cpu_write_byte(cpu,value,address,gba_nonsequential_access);
        }
        else{
            gba_cpu_write_word(cpu,value,address,gba_nonsequential_access);
        }

        if(write_back || !pre){
            cpu->r[rn] += offset;
        }
    }

    if((rd == 15 && load) || (rn == 15 && (write_back || !pre))){
        cpu->pipeline.reload = true;
    }
}

void gba_cpu_arm_block_data_transfer(gba_cpu_t* cpu,uint32_t opcode){
    bool pre = opcode & (1 << 24);
    bool add_offset = opcode & (1 << 23);
    bool s = opcode & (1 << 22);
    bool write_back = opcode & (1 << 21);
    bool load = opcode & (1 << 20);

    // R15 should not be used as the base register in any LDM or STM instruction
    uint8_t rn = (opcode >> 16) & 15;

    uint16_t list = opcode & 0xFFFF;

    uint32_t bytes = 0;

    if(list){
        bytes = __builtin_popcount(list) * 4;
    }
    else{
        // Empty list: R15 loaded/stored, and Rn=Rn+/-64
        list = 1 << 15;
        bytes = 64;
    }


    uint32_t address = cpu->r[rn];

    uint32_t write_back_address = address + (add_offset ? bytes : -bytes);

    if(add_offset){
        if(pre) address += 4;
    }
    else{
        address -= bytes;
        if(!pre) address += 4;
    }


    bool r15_in_list = list & (1 << 15);

    uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;

    if(s && (!r15_in_list || !load)){
        gba_cpu_set_mode(cpu,gba_cpu_user_mode);
    }

    uint8_t access = gba_nonsequential_access;

    if(load){
        //A LDM will always overwrite the updated base if the base is in the list.
        if(write_back){
            cpu->r[rn] = write_back_address;
        }

        for(int i = 0; i < 16; ++i){
            
            if(!(list & (1 << i))) continue;

            cpu->r[i] = gba_cpu_read_word(cpu,address,access);
            
            address += 4;

            access = gba_sequential_access;
        }

        gba_cpu_idle_cycle(cpu);
    }
    else{
        bool first = true;

        for(int i = 0; i < 16; ++i){
            
            if(!(list & (1 << i))) continue;

            gba_cpu_write_word(cpu,cpu->r[i] + ((i == 15) ? 4 : 0),address,access);

            address += 4;

            access = gba_sequential_access;

            // When write-back is specified, the base is written back at the end
            // of the second cycle of the instruction.
            if(first && write_back){
                cpu->r[rn] = write_back_address;
            }

            first = false;
        }
    }

    if(load && s && r15_in_list && mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
        gba_cpu_set_cpsr(cpu,cpu->spsr[gba_cpu_mode_bank[mode]]);
    }
    else{
        gba_cpu_set_mode(cpu,mode);
    }

    if((r15_in_list && load) || (rn == 15 && write_back)){
        cpu->pipeline.reload = true;
    }
}

void gba_cpu_arm_halfword_data_transfer(gba_cpu_t* cpu,uint32_t opcode){
    bool pre = opcode & (1 << 24);
    bool add_offset = opcode & (1 << 23);
    bool immediate_offset = opcode & (1 << 22);
    bool write_back = opcode & (1 << 21);
    bool load = opcode & (1 << 20);
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    uint8_t operation = (opcode >> 5) & 3;

    uint32_t offset = 0;

    if(immediate_offset){
        offset = ((opcode >> 4) & 0xF0) | (opcode & 0x0F);
    }
    else{
        // R15 should not be specified as the register offset (Rm)
        uint8_t rm = opcode & 15;
        offset = cpu->r[rm];
    }

    // When using R15 as the base register you must remember it contains an address 8 bytes on
    // from the address of the current instruction
    uint32_t address = cpu->r[rn];

    if(!add_offset) offset = -offset;

    if(pre) address += offset;

    if(load){
        uint32_t value = 0;

        switch(operation){
            //LDRH
            case 1: value = gba_cpu_read_halfword_rotate(cpu,address,gba_nonsequential_access); break;
            //LDRSB
            case 2: value = gba_cpu_read_signed_byte(cpu,address,gba_nonsequential_access); break;
            //LDRSH
            case 3: value = gba_cpu_read_signed_halfword(cpu,address,gba_nonsequential_access); break;
        }

        gba_cpu_idle_cycle(cpu);
        
        if(write_back || !pre){
            cpu->r[rn] += offset + ((rn == 15) ? 4 : 0);
        }

        cpu->r[rd] = value;
    }
    else{
        // When R15 is the source register (Rd) of a Half-word store (STRH) instruction, the
        // stored address will be address of the instruction plus 12.
        uint32_t value = cpu->r[rd] + ((rd == 15) ? 4 : 0);

        switch(operation){
            //STRH
            case 1: gba_cpu_write_halfword(cpu,value,address,gba_nonsequential_access); break;
            //STRSB
            case 2: gba_cpu_write_byte(cpu,value,address,gba_nonsequential_access); break;
            //STRSH
            case 3: gba_cpu_write_halfword(cpu,value,address,gba_nonsequential_access); break;
        }

        if(write_back || !pre){
            cpu->r[rn] += offset + ((rn == 15) ? 4 : 0);
        }
    }

    if((rd == 15 && load) || (rn == 15 && (write_back || !pre))){
        cpu->pipeline.reload = true;
    }
}


void gba_cpu_arm_branch_exchange(gba_cpu_t* cpu,uint32_t opcode){
    bool is_spsr = opcode & (1 << 22);
    uint32_t rd = (opcode >> 12) & 15;
    uint32_t rn = cpu->r[opcode & 15];

    uint32_t mask = 0x00;

    // Flags
    if(opcode & (1 << 19)) mask |= 0xF0000000;
    // Control
    if(opcode & (1 << 16)) mask |= 0x000000FF;

    uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;

    if(is_spsr){
        // Since there is no SPSR for User/System modes, nothing is done according to the ROM psr.gba
        if(mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
            
            uint8_t mode_bank = gba_cpu_mode_bank[mode];

            if(mask == 0xF00000FF){
                if(rn & 1){
                    cpu->spsr[mode_bank] |= gba_cpu_thumb_flag;
                }
            }
            else{
                cpu->spsr[mode_bank] = (rn & mask) | (cpu->spsr[mode_bank] & ~mask) | 0x10;
            }
        }
    }
    else{
        if(mask == 0xF00000FF){
            if(rn & 1){
                cpu->cpsr |= gba_cpu_thumb_flag;
            }
        }
        else{
            // In user mode, the CPSR control bits cannot be modified
            if(mode == gba_cpu_user_mode){
                mask &= ~0x000000FF;
            }

            gba_cpu_set_cpsr(cpu,(rn & mask) | (cpu->cpsr & ~mask));
        }
    }

    cpu->r[rd] = rn;

    if(rd == 15){
        cpu->pipeline.reload = true;
    }
}

void gba_cpu_arm_branch_and_branch_link(gba_cpu_t* cpu,uint32_t opcode){
    bool link = opcode & (1 << 24);

    uint32_t offset = opcode & 0x00FFFFFF;

    if(offset & 0x00800000){
        offset |= 0xFF000000;
    }

    offset <<= 2;

    if(link){
        cpu->r[14] = cpu->r[15] - 4;
    }

    cpu->r[15] += offset;

    cpu->pipeline.reload = true;
}


void gba_cpu_arm_swi(gba_cpu_t* cpu,uint32_t opcode){
    gba_unused(opcode);

    cpu->spsr[gba_cpu_supervisor_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_supervisor_mode);

    cpu->r[14] = cpu->r[15] - 4;

    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_software_interrupt_vector;

    cpu->pipeline.reload = true;
}


void gba_cpu_arm_undefined(gba_cpu_t* cpu,uint32_t opcode){
    gba_unused(opcode);

    gba_cpu_idle_cycle(cpu);

    cpu->spsr[gba_cpu_undefined_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_undefined_mode);

    cpu->r[14] = cpu->r[15] - 4;

    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_undefined_vector;

    cpu->pipeline.reload = true;
}
