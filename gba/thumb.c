#include "thumb.h"
#include "cpu.h"
#include "gba.h"
#include "multiplication.h"

gba_cpu_thumb_callback_t gba_cpu_thumb_table[1024] = {NULL};
uint8_t gba_thumb_category[1024] = {0};


void gba_init_thumb_table(){

    for(int i = 0; i < 1024; ++i){
        gba_cpu_thumb_table[i] = gba_cpu_thumb_undefined;
        gba_thumb_category[i] = gba_thumb_undefined;
    }

    // Move Shifted Register
    // 000x_xxxx_xx--_----
    for(int i = 0; i <= 0x7F; ++i){
        gba_thumb_category[i] = gba_thumb_move_shifted_register;
    }
    // Move Shifted Register LSL
    // 0000_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x00 | i] = gba_cpu_thumb_move_shifted_register_lsl;
    }
    // Move Shifted Register LSR
    // 0000_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x20 | i] = gba_cpu_thumb_move_shifted_register_lsr;
    }
    // Move Shifted Register ASR
    // 0001_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x40 | i] = gba_cpu_thumb_move_shifted_register_asr;
    }


    // Add/Subtract
    // 0001_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_thumb_category[0x60 | i] = gba_thumb_add_subtract;
    }
    // Add/Subtract ADD Register
    // 0001_100x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x60 | i] = gba_cpu_thumb_add_subtract_add_register;
    }
    // Add/Subtract SUB Register
    // 0001_101x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x68 | i] = gba_cpu_thumb_add_subtract_sub_register;
    }
    // Add/Subtract ADD Immediate
    // 0001_110x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x70 | i] = gba_cpu_thumb_add_subtract_add_immediate;
    }
    // Add/Subtract SUB Immediate
    // 0001_111x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x78 | i] = gba_cpu_thumb_add_subtract_sub_immediate;
    }


    // Move/Compare/Add/Subtract immediate
    // 001x_xxxx_xx--_----
    for(int i = 0; i <= 0x7F; ++i){
        gba_thumb_category[0x80 | i] = gba_thumb_mov_cmp_add_sub_immediate;
    }
    // MOV immediate
    // 0010_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x80 | i] = gba_cpu_thumb_mov_immediate;
    }
    // CMP immediate
    // 0010_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0xA0 | i] = gba_cpu_thumb_cmp_immediate;
    }
    // ADD immediate
    // 0011_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0xC0 | i] = gba_cpu_thumb_add_immediate;
    }
    // SUB immediate
    // 0011_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0xE0 | i] = gba_cpu_thumb_sub_immediate;
    }


    // ALU operations
    // 0100_00xx_xx--_----
    for(int i = 0; i <= 0x0F; ++i){
        gba_thumb_category[0x100 | i] = gba_thumb_alu_operations;
    }
    gba_cpu_thumb_table[0x100] = gba_cpu_thumb_alu_and;
    gba_cpu_thumb_table[0x101] = gba_cpu_thumb_alu_eor;
    gba_cpu_thumb_table[0x102] = gba_cpu_thumb_alu_lsl;
    gba_cpu_thumb_table[0x103] = gba_cpu_thumb_alu_lsr;
    gba_cpu_thumb_table[0x104] = gba_cpu_thumb_alu_asr;
    gba_cpu_thumb_table[0x105] = gba_cpu_thumb_alu_adc;
    gba_cpu_thumb_table[0x106] = gba_cpu_thumb_alu_sbc;
    gba_cpu_thumb_table[0x107] = gba_cpu_thumb_alu_ror;
    gba_cpu_thumb_table[0x108] = gba_cpu_thumb_alu_tst;
    gba_cpu_thumb_table[0x109] = gba_cpu_thumb_alu_neg;
    gba_cpu_thumb_table[0x10A] = gba_cpu_thumb_alu_cmp;
    gba_cpu_thumb_table[0x10B] = gba_cpu_thumb_alu_cmn;
    gba_cpu_thumb_table[0x10C] = gba_cpu_thumb_alu_orr;
    gba_cpu_thumb_table[0x10D] = gba_cpu_thumb_alu_mul;
    gba_cpu_thumb_table[0x10E] = gba_cpu_thumb_alu_bic;
    gba_cpu_thumb_table[0x10F] = gba_cpu_thumb_alu_mvn;


    // Hi Register Operations/Branch Exchange
    // 0100_01xx_xx--_----
    for(int i = 0; i <= 0x0F; ++i){
        gba_thumb_category[0x110 | i] = gba_thumb_hi_register_and_branch_exchange;
    }
    // Hi Register ADD
    // 0100_0100_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x110 | i] = gba_cpu_thumb_hi_register_add;
    }
    // Hi Register CMP
    // 0100_0101_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x114 | i] = gba_cpu_thumb_hi_register_cmp;
    }
    // Hi Register MOV
    // 0100_0110_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x118 | i] = gba_cpu_thumb_hi_register_mov;
    }
    // Hi Register BX
    // 0100_0111_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x11C | i] = gba_cpu_thumb_hi_register_bx;
    }


    // PC-Relative Load
    // 0100_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        int index = 0x120 | i;
        gba_cpu_thumb_table[index] = gba_cpu_thumb_pc_relative_load;
        gba_thumb_category[index] = gba_thumb_pc_relative_load;
    }

    // Load/Store With Register Offset
    // 0101_xx0x_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_thumb_category[0x140 | ((i & 0x18) << 0x01) | (i & 0x07)] = gba_thumb_load_store_with_register_offset;
    }
    // Store With Register Offset Word
    // 0101_000x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x140 | i] = gba_cpu_thumb_store_with_register_offset_word;
    }
    // Store With Register Offset Byte
    // 0101_010x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x150 | i] = gba_cpu_thumb_store_with_register_offset_byte;
    }
    // Load With Register Offset Word
    // 0101_100x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x160 | i] = gba_cpu_thumb_load_with_register_offset_word;
    }
    // Store With Register Offset Byte
    // 0101_110x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x170 | i] = gba_cpu_thumb_load_with_register_offset_byte;
    }

    // Load/Store Sign-Extended Byte/Halfword
    // 0101_xx1x_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_thumb_category[0x148 | ((i & 0x18) << 0x01) | (i & 0x07)] = gba_thumb_load_store_sign_extended_byte_halfword;
    }
    // Store Unsigned Halfword
    // 0101_001x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x148 | i] = gba_cpu_thumb_store_unsigned_halfword;
    }
    // Load Signed Byte
    // 0101_011x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x158 | i] = gba_cpu_thumb_load_signed_byte;
    }
    // Load Unsigned Halfowrd
    // 0101_101x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x168 | i] = gba_cpu_thumb_load_unsigned_halfword;
    }
    // Load Signed Halfword
    // 0101_111x_xx--_----
    for(int i = 0; i <= 0x07; ++i){
        gba_cpu_thumb_table[0x178 | i] = gba_cpu_thumb_load_signed_halfword;
    }


    // Load/Store With Immediate Offset
    // 011x_xxxx_xx--_----
    for(int i = 0; i <= 0x7F; ++i){
        gba_thumb_category[0x180 | i] = gba_thumb_load_store_with_immediate_offset;
    }
    // Store With Immediate Offset Word
    // 0110_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x180 | i] = gba_cpu_thumb_store_with_immediate_offset_word;
    }
    // Load With Immediate Offset Word
    // 0110_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x1A0 | i] = gba_cpu_thumb_load_with_immediate_offset_word;
    }
    // Store With Immediate Offset Byte
    // 0111_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x1C0 | i] = gba_cpu_thumb_store_with_immediate_offset_byte;
    }
    // Load With Immediate Offset Byte
    // 0111_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x1E0 | i] = gba_cpu_thumb_load_with_immediate_offset_byte;
    }


    // Load/Store Halfword
    // 1000_xxxx_xx--_----
    for(int i = 0; i <= 0x3F; ++i){
        gba_thumb_category[0x200 | i] = gba_thumb_load_store_halfword;
    }
    // Store Halfword
    // 1000_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x200 | i] = gba_cpu_thumb_store_halfword;
    }
    // Load Halfword
    // 1000_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x220 | i] = gba_cpu_thumb_load_halfword;
    }


    // SP-Relative Load/Store
    // 1001_xxxx_xx--_----
    for(int i = 0; i <= 0x3F; ++i){
        gba_thumb_category[0x240 | i] = gba_thumb_sp_relative_load_store;
    }
    // SP-Relative Store
    // 1001_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x240 | i] = gba_cpu_thumb_sp_relative_store;
    }
    // SP-Relative Load
    // 1001_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x260 | i] = gba_cpu_thumb_sp_relative_load;
    }


    // Load Address
    // 1010_xxxx_xx--_----
    for(int i = 0; i <= 0x3F; ++i){
        gba_thumb_category[0x280 | i] = gba_thumb_load_address;
    }
    // Load Address PC
    // 1010_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x280 | i] = gba_cpu_thumb_load_address_pc;
    }
    // Load Address SP
    // 1010_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x2A0 | i] = gba_cpu_thumb_load_address_sp;
    }

    // Add Offset To Stack Pointer
    // 1011_0000_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_thumb_category[0x2C0 | i] = gba_thumb_add_offset_to_stack_pointer;
    }
    // Add Offset To Stack Pointer
    // 1011_0000_0x--_----
    for(int i = 0; i <= 0x01; ++i){
        gba_cpu_thumb_table[0x2C0 | i] = gba_cpu_thumb_add_offset_to_stack_pointer;
    }
    // Subtract Offset To Stack Pointer
    // 1011_0000_1x--_----
    for(int i = 0; i <= 0x01; ++i){
        gba_cpu_thumb_table[0x2C2 | i] = gba_cpu_thumb_sub_offset_to_stack_pointer;
    }


    // Push/Pop Registers
    // 1011_x10x_xx--_----
    for(int i = 0; i <= 0x0F; ++i){
        gba_thumb_category[0x2D0 | ((i & 0x08) << 0x02) | (i & 0x07)] = gba_thumb_push_pop_registers;
    }
    // Push Registers
    // 1011_0100_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x2D0 | i] = gba_cpu_thumb_push_registers;
    }
    // Push Registers Ex
    // 1011_0101_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x2D4 | i] = gba_cpu_thumb_push_registers_ex;
    }
    // Pop Registers
    // 1011_1100_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x2F0 | i] = gba_cpu_thumb_pop_registers;
    }
    // Pop Registers Ex
    // 1011_1101_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        gba_cpu_thumb_table[0x2F4 | i] = gba_cpu_thumb_pop_registers_ex;
    }


    // Multiple Load/Store
    // 1100_xxxx_xx--_----
    for(int i = 0; i <= 0x3F; ++i){
        gba_thumb_category[0x300 | i] = gba_thumb_multiple_load_store;
    }
    // Multiple Store
    // 1100_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x300 | i] = gba_cpu_thumb_multiple_store;
    }
    // Multiple Load
    // 1100_1xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        gba_cpu_thumb_table[0x320 | i] = gba_cpu_thumb_multiple_load;
    }


    // Conditional Branch
    // 1101_xxxx_xx--_----
    for(int i = 0; i <= 0x3F; ++i){
        int index = 0x340 | i;
        gba_cpu_thumb_table[index] = gba_cpu_thumb_conditional_branch;
        gba_thumb_category[index] = gba_thumb_conditional_branch;
    }

    // SWI
    // 1101_1111_xx--_----
    for(int i = 0; i <= 0x03; ++i){
        int index = 0x37C | i;
        gba_cpu_thumb_table[index] = gba_cpu_thumb_swi;
        gba_thumb_category[index] = gba_thumb_swi;
    }

    // Unconditional Branch
    // 1110_0xxx_xx--_----
    for(int i = 0; i <= 0x1F; ++i){
        int index = 0x380 | i;
        gba_cpu_thumb_table[index] = gba_cpu_thumb_unconditional_branch;
        gba_thumb_category[index] = gba_thumb_unconditional_branch;
    }
    
    // Long Branch With Link
    // 1111_xxxx_xx--_----
    for(int i = 0; i <= 0x3F; ++i){
        int index = 0x3C0 | i;
        gba_cpu_thumb_table[index] = gba_cpu_thumb_long_branch_with_link;
        gba_thumb_category[index] = gba_thumb_long_branch_with_link;
    }
}


void gba_cpu_thumb_move_shifted_register_lsl(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t shift = (opcode >> 6) & 31;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    
    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_lsl(cpu->r[rs],shift,carry);

    gba_cpu_set_flag(gba_cpu_zero_flag,!result);
    gba_cpu_set_flag(gba_cpu_negative_flag,result & (1 << 31));
    gba_cpu_set_flag(gba_cpu_carry_flag,carry);
    
    cpu->r[rd] = result;
}

void gba_cpu_thumb_move_shifted_register_lsr(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t shift = (opcode >> 6) & 31;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    
    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_lsr(cpu->r[rs],!shift ? 32 : shift,carry);

    gba_cpu_set_flag(gba_cpu_zero_flag,!result);
    gba_cpu_set_flag(gba_cpu_negative_flag,result & (1 << 31));
    gba_cpu_set_flag(gba_cpu_carry_flag,carry);
    
    cpu->r[rd] = result;
}

void gba_cpu_thumb_move_shifted_register_asr(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t shift = (opcode >> 6) & 31;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    
    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_asr(cpu->r[rs],!shift ? 32 : shift,carry);

    gba_cpu_set_flag(gba_cpu_zero_flag,!result);
    gba_cpu_set_flag(gba_cpu_negative_flag,result & (1 << 31));
    gba_cpu_set_flag(gba_cpu_carry_flag,carry);
    
    cpu->r[rd] = result;
}


void gba_cpu_thumb_add_subtract_add_register(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rn = (opcode >> 6) & 7;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rs],cpu->r[rn],0,true);
}

void gba_cpu_thumb_add_subtract_sub_register(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rn = (opcode >> 6) & 7;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rs],~cpu->r[rn],1,true);
}

void gba_cpu_thumb_add_subtract_add_immediate(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rn = (opcode >> 6) & 7;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rs],rn,0,true);
}

void gba_cpu_thumb_add_subtract_sub_immediate(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rn = (opcode >> 6) & 7;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rs],~rn,1,true);
}


void gba_cpu_thumb_mov_immediate(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint8_t offset = opcode & 0xFF;
    cpu->r[rd] = offset;
    gba_cpu_set_nz_flag(offset);
}

void gba_cpu_thumb_cmp_immediate(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint8_t offset = opcode & 0xFF;
    gba_cpu_alu_arithmetic(cpu->r[rd],~offset,1,true);
}

void gba_cpu_thumb_add_immediate(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint8_t offset = opcode & 0xFF;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rd],offset,0,true);
}

void gba_cpu_thumb_sub_immediate(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint8_t offset = opcode & 0xFF;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rd],~offset,1,true);
}


void gba_cpu_thumb_alu_and(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    
    uint32_t result = cpu->r[rd] & cpu->r[rs];
    
    gba_cpu_set_nz_flag(result);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_eor(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    
    uint32_t result = cpu->r[rd] ^ cpu->r[rs];
    
    gba_cpu_set_nz_flag(result);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_lsl(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_lsl(cpu->r[rd],cpu->r[rs] & 255,carry);
    
    gba_cpu_set_logical_flag(result,carry);

    gba_cpu_idle_cycle(cpu);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_lsr(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_lsr(cpu->r[rd],cpu->r[rs] & 255,carry);
    
    gba_cpu_set_logical_flag(result,carry);

    gba_cpu_idle_cycle(cpu);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_asr(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_asr(cpu->r[rd],cpu->r[rs] & 255,carry);
    
    gba_cpu_set_logical_flag(result,carry);

    gba_cpu_idle_cycle(cpu);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_adc(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rd],cpu->r[rs],cpu->cpsr & gba_cpu_carry_flag,true);
}

void gba_cpu_thumb_alu_sbc(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(cpu->r[rd],~cpu->r[rs],cpu->cpsr & gba_cpu_carry_flag,true);
}

void gba_cpu_thumb_alu_ror(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    bool carry = cpu->cpsr & gba_cpu_carry_flag;
    
    uint32_t result = gba_cpu_ror(cpu->r[rd],cpu->r[rs] & 255,carry);
    
    gba_cpu_set_logical_flag(result,carry);
    
    gba_cpu_idle_cycle(cpu);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_tst(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t result = cpu->r[rd] & cpu->r[rs];
    
    gba_cpu_set_nz_flag(result);
}

void gba_cpu_thumb_alu_neg(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    cpu->r[rd] = gba_cpu_alu_arithmetic(0,~cpu->r[rs],1,true);
}

void gba_cpu_thumb_alu_cmp(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    gba_cpu_alu_arithmetic(cpu->r[rd],~cpu->r[rs],1,true);
}

void gba_cpu_thumb_alu_cmn(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    gba_cpu_alu_arithmetic(cpu->r[rd],cpu->r[rs],0,true);
}

void gba_cpu_thumb_alu_orr(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t result = cpu->r[rd] | cpu->r[rs];
    
    gba_cpu_set_nz_flag(result);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_mul(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_multi_output_t output = gba_mul(cpu->r[rs],cpu->r[rd]);

    while(output.cycles--) gba_cpu_idle_cycle(cpu);

    gba_cpu_set_flag(gba_cpu_zero_flag,!output.result);
    gba_cpu_set_flag(gba_cpu_negative_flag,emu_bit(output.result,31));
    gba_cpu_set_flag(gba_cpu_carry_flag,output.carry);

    cpu->r[rd] = output.result;
}

void gba_cpu_thumb_alu_bic(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t result = cpu->r[rd] & ~cpu->r[rs];

    gba_cpu_set_nz_flag(result);

    cpu->r[rd] = result;
}

void gba_cpu_thumb_alu_mvn(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t result = ~cpu->r[rs];

    gba_cpu_set_nz_flag(result);

    cpu->r[rd] = result;
}


void gba_cpu_thumb_hi_register_add(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    if(opcode & (1 << 6)) rs |= 0x08;

    uint8_t rd = opcode & 7;
    if(opcode & (1 << 7)) rd |= 0x08;

    cpu->r[rd] += cpu->r[rs];

    if(rd == 15) cpu->pipeline.reload = true;
}

void gba_cpu_thumb_hi_register_cmp(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    if(opcode & (1 << 6)) rs |= 0x08;

    uint8_t rd = opcode & 7;
    if(opcode & (1 << 7)) rd |= 0x08;

    gba_cpu_alu_arithmetic(cpu->r[rd],~cpu->r[rs],1,true);
}

void gba_cpu_thumb_hi_register_mov(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    if(opcode & (1 << 6)) rs |= 0x08;

    uint8_t rd = opcode & 7;
    if(opcode & (1 << 7)) rd |= 0x08;

    cpu->r[rd] = cpu->r[rs];

    if(rd == 15) cpu->pipeline.reload = true;
}

void gba_cpu_thumb_hi_register_bx(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rs = (opcode >> 3) & 7;
    if(opcode & (1 << 6)) rs |= 0x08;

    uint8_t rd = opcode & 7;
    if(opcode & (1 << 7)) rd |= 0x08;

    cpu->r[15] = cpu->r[rs];

    if(!(cpu->r[rs] & 1)) cpu->cpsr &= ~gba_cpu_thumb_flag;

    cpu->pipeline.reload = true;
}


void gba_cpu_thumb_pc_relative_load(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;

    // The value of the PC will be 4 bytes greater than the address of this instruction, but bit
    // 1 of the PC is forced to 0 to ensure it is word aligned.
    uint32_t address = (cpu->r[15] & ~2) + offset;

    // LDR Rd, [PC,#Imm]
    cpu->r[rd] = gba_cpu_read_word(cpu,address,gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}


void gba_cpu_thumb_store_with_register_offset_word(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_cpu_write_word(cpu,cpu->r[rd],cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);
}

void gba_cpu_thumb_store_with_register_offset_byte(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_cpu_write_byte(cpu,cpu->r[rd],cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);
}

void gba_cpu_thumb_load_with_register_offset_word(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;
    
    cpu->r[rd] = gba_cpu_read_word_rotate(cpu,cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_load_with_register_offset_byte(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_byte(cpu,cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}


void gba_cpu_thumb_store_unsigned_halfword(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_cpu_write_halfword(cpu,cpu->r[rd],cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);
}

void gba_cpu_thumb_load_signed_byte(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_signed_byte(cpu,cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_load_unsigned_halfword(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_halfword_rotate(cpu,cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_load_signed_halfword(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_signed_halfword(cpu,cpu->r[rb] + cpu->r[ro],gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}


void gba_cpu_thumb_store_with_immediate_offset_word(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t offset = (opcode >> 6) & 31;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_cpu_write_word(cpu,cpu->r[rd],cpu->r[rb] + (offset << 2),gba_nonsequential_access);
}

void gba_cpu_thumb_load_with_immediate_offset_word(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t offset = (opcode >> 6) & 31;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_word_rotate(cpu,cpu->r[rb] + (offset << 2),gba_nonsequential_access);
    
    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_store_with_immediate_offset_byte(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t offset = (opcode >> 6) & 31;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_cpu_write_byte(cpu,cpu->r[rd],cpu->r[rb] + offset,gba_nonsequential_access);
}

void gba_cpu_thumb_load_with_immediate_offset_byte(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t offset = (opcode >> 6) & 31;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_byte(cpu,cpu->r[rb] + offset,gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}


void gba_cpu_thumb_load_halfword(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t offset = ((opcode >> 5) & 0x3E);
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    cpu->r[rd] = gba_cpu_read_halfword_rotate(cpu,cpu->r[rb] + offset,gba_nonsequential_access);

    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_store_halfword(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t offset = ((opcode >> 5) & 0x3E);
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_cpu_write_halfword(cpu,cpu->r[rd],cpu->r[rb] + offset,gba_nonsequential_access);
}

void gba_cpu_thumb_sp_relative_load(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;

    cpu->r[rd] = gba_cpu_read_word_rotate(cpu,cpu->r[13] + offset,gba_nonsequential_access);
    
    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_sp_relative_store(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;

    gba_cpu_write_word(cpu,cpu->r[rd],cpu->r[13] + offset,gba_nonsequential_access);
}


void gba_cpu_thumb_load_address_sp(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;
    cpu->r[rd] = cpu->r[13] + offset;
}

void gba_cpu_thumb_load_address_pc(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;
    // The value of the PC will be 4 bytes greater than the address of the instruction
    // before bit 1 is forced to 0.
    cpu->r[rd] = (cpu->r[15] & ~2) + offset;
}

void gba_cpu_thumb_sub_offset_to_stack_pointer(gba_cpu_t* cpu,uint16_t opcode){
    uint32_t offset = (opcode & 0x7F) << 0x02;
    cpu->r[13] -= offset;
}

void gba_cpu_thumb_add_offset_to_stack_pointer(gba_cpu_t* cpu,uint16_t opcode){
    uint32_t offset = (opcode & 0x7F) << 0x02;
    cpu->r[13] += offset;
}


void gba_cpu_thumb_push_registers(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t list = opcode & 0xFF;

    // Empty Rlist: R15 loaded/stored (ARMv4 only), and Rb=Rb+40h (ARMv4-v5).
    if(!list){
        cpu->r[13] -= 64;
        // Whenever R15 is stored to memory the stored value is the address of the STM
        // instruction plus 6.
        gba_cpu_write_word(cpu,cpu->r[15] + 2,cpu->r[13],gba_nonsequential_access);
        return;
    }

    uint8_t bytes = __builtin_popcount(list) * 4;

    cpu->r[13] -= bytes;

    uint32_t address = cpu->r[13];

    int i = __builtin_ctz(list); list &= list - 1;
    gba_cpu_write_word(cpu,cpu->r[i],address,gba_nonsequential_access);
    address += 4;

    while(list){
        i = __builtin_ctz(list); list &= list - 1;
        gba_cpu_write_word(cpu,cpu->r[i],address,gba_sequential_access);
        address += 4;
    }
}

void gba_cpu_thumb_push_registers_ex(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t list = opcode & 0xFF;

    uint8_t bytes = (__builtin_popcount(list) + 1) * 4;

    cpu->r[13] -= bytes;

    uint32_t address = cpu->r[13];

    uint8_t access = gba_nonsequential_access;

    while(list){
        int i = __builtin_ctz(list); list &= list - 1;
        gba_cpu_write_word(cpu,cpu->r[i],address,access);
        address += 4;
        access = gba_sequential_access;
    }

    gba_cpu_write_word(cpu,cpu->r[14],address,access);
}

void gba_cpu_thumb_pop_registers(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t list = opcode & 0xFF;

    // Empty Rlist: R15 loaded/stored (ARMv4 only), and Rb=Rb+40h (ARMv4-v5).
    if(!list){
        cpu->r[15] = gba_cpu_read_word(cpu,cpu->r[13],gba_nonsequential_access);

        cpu->r[13] += 64;

        gba_cpu_idle_cycle(cpu);

        cpu->pipeline.reload = true;
        return;
    }

    uint8_t bytes = __builtin_popcount(list) * 4;

    uint32_t address = cpu->r[13];

    cpu->r[13] += bytes;

    int i = __builtin_ctz(list); list &= list - 1;
    cpu->r[i] = gba_cpu_read_word(cpu,address,gba_nonsequential_access);
    address += 4;

    while(list){
        i = __builtin_ctz(list); list &= list - 1;
        cpu->r[i] = gba_cpu_read_word(cpu,address,gba_sequential_access);
        address += 4;
    }

    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_pop_registers_ex(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t list = opcode & 0xFF;

    uint8_t bytes = (__builtin_popcount(list) + 1) * 4;

    uint32_t address = cpu->r[13];

    cpu->r[13] += bytes;

    uint8_t access = gba_nonsequential_access;

    while(list){
        int i = __builtin_ctz(list); list &= list - 1;
        cpu->r[i] = gba_cpu_read_word(cpu,address,access);
        address += 4;
        access = gba_sequential_access;
    }

    cpu->r[15] = gba_cpu_read_word(cpu,address,access);

    gba_cpu_idle_cycle(cpu);

    cpu->pipeline.reload = true;
}


void gba_cpu_thumb_multiple_load(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rb = (opcode >> 8) & 7;
    uint8_t list = opcode & 0xFF;

    // Empty Rlist: R15 loaded/stored (ARMv4 only), and Rb=Rb+40h (ARMv4-v5).
    if(!list){
        cpu->r[15] = gba_cpu_read_word(cpu,cpu->r[rb],gba_nonsequential_access);

        gba_cpu_idle_cycle(cpu);

        cpu->pipeline.reload = true;

        cpu->r[rb] += 64;

        return;
    }

    uint32_t address = cpu->r[rb];

    uint32_t bytes = __builtin_popcount(list) * 4;

    // A LDM will always overwrite the updated base if the base is in the list.
    cpu->r[rb] += bytes;

    int i = __builtin_ctz(list); list &= list - 1;
    cpu->r[i] = gba_cpu_read_word(cpu,address,gba_nonsequential_access);
    address += 4;

    while(list){
        i = __builtin_ctz(list); list &= list - 1;
        cpu->r[i] = gba_cpu_read_word(cpu,address,gba_sequential_access);
        address += 4;
    }

    gba_cpu_idle_cycle(cpu);
}

void gba_cpu_thumb_multiple_store(gba_cpu_t* cpu,uint16_t opcode){
    uint8_t rb = (opcode >> 8) & 7;
    uint8_t list = opcode & 0xFF;

    // Empty Rlist: R15 loaded/stored (ARMv4 only), and Rb=Rb+40h (ARMv4-v5).
    if(!list){
        // Whenever R15 is stored to memory the stored value is the address of the STM
        // instruction plus 6.
        gba_cpu_write_word(cpu,cpu->r[15] + 2,cpu->r[rb],gba_nonsequential_access);

        cpu->r[rb] += 64;

        return;
    }

    uint32_t address = cpu->r[rb];

    uint32_t bytes = __builtin_popcount(list) * 4;

    int i = __builtin_ctz(list); list &= list - 1;
    gba_cpu_write_word(cpu,cpu->r[i],address,gba_nonsequential_access);
    address += 4;

    cpu->r[rb] += bytes;

    while(list){
        i = __builtin_ctz(list); list &= list - 1;
        gba_cpu_write_word(cpu,cpu->r[i],address,gba_sequential_access);
        address += 4;
    }
}


void gba_cpu_thumb_conditional_branch(gba_cpu_t* cpu,uint16_t opcode){

    if(gba_cpu_condition_table[((opcode >> 4) & 0xF0) | (cpu->cpsr >> 28)]){

        uint32_t offset = opcode & 0xFF;

        if(offset & 0x00000080){
            offset |= 0xFFFFFF00;
        }

        offset <<= 1;

        cpu->r[15] += offset;

        cpu->pipeline.reload = true;
    }
}

void gba_cpu_thumb_swi(gba_cpu_t* cpu,uint16_t opcode){
    emu_unused(opcode);

    cpu->spsr[gba_cpu_supervisor_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_supervisor_mode);

    cpu->r[14] = cpu->r[15] - 2;

    cpu->cpsr &= ~gba_cpu_thumb_flag;
    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_software_interrupt_vector;

    cpu->pipeline.reload = true;
}

void gba_cpu_thumb_unconditional_branch(gba_cpu_t* cpu,uint16_t opcode){
    uint32_t offset = opcode & 0x07FF;

    if(offset & 0x0400){
        offset |= 0xFFFFF800;
    }

    offset <<= 1;

    cpu->r[15] += offset;

    cpu->pipeline.reload = true;
}

void gba_cpu_thumb_long_branch_with_link(gba_cpu_t* cpu,uint16_t opcode){
    bool low_offset = opcode & (1 << 11);
    uint32_t offset = opcode & 0x07FF;
    
    if(low_offset){
        offset = cpu->r[14] + (offset << 1);
        
        cpu->r[14] = (cpu->r[15] - 2) | 1;

        cpu->r[15] = offset;

        cpu->pipeline.reload = true;
    } 
    else{
        offset <<= 12;

        if(offset & 0x400000){
            offset |= 0xFF800000;
        }

        cpu->r[14] = cpu->r[15] + offset;
    }
}


void gba_cpu_thumb_undefined(gba_cpu_t* cpu,uint16_t opcode){
    emu_unused(opcode);

    gba_cpu_idle_cycle(cpu);

    cpu->spsr[gba_cpu_undefined_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_undefined_mode);

    cpu->r[14] = cpu->r[15] - 2;

    cpu->cpsr &= ~gba_cpu_thumb_flag;
    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_undefined_vector;

    cpu->pipeline.reload = true;
}