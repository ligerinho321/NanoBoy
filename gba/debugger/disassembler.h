#pragma once

#include "../utils.h"

typedef struct _gba_disassembler_t {
    gba_t* gba;
    
    uint32_t pc;
    
    bool show_byte_code;
    bool use_lower_case;

    char* dst;
    int len;
    int cap;
} gba_disassembler_t;


extern const char* gba_cond_str[16];

extern const char* gba_r_str[16];

extern const char* gba_shift_str[4];

extern const char* gba_arm_alu_str[16];

extern const char* gba_thumb_alu_str[16];

#ifdef __cplusplus
extern "C" {
#endif

void gba_disassembler_disassemble(gba_disassembler_t* ctx);


void gba_disassembler_arm_data_processing(gba_disassembler_t* ctx,uint32_t opcode);

void gba_disassembler_arm_msr(gba_disassembler_t* ctx,uint32_t opcode);
void gba_disassembler_arm_mrs(gba_disassembler_t* ctx,uint32_t opcode);

void gba_disassembler_arm_multiply(gba_disassembler_t* ctx,uint32_t opcode);
void gba_disassembler_arm_multiply_long(gba_disassembler_t* ctx,uint32_t opcode);

void gba_disassembler_arm_single_data_swap(gba_disassembler_t* ctx,uint32_t opcode);
void gba_disassembler_arm_single_data_transfer(gba_disassembler_t* ctx,uint32_t opcode);
void gba_disassembler_arm_block_data_transfer(gba_disassembler_t* ctx,uint32_t opcode);
void gba_disassembler_arm_halfword_data_transfer(gba_disassembler_t* ctx,uint32_t opcode);

void gba_disassembler_arm_branch_exchange(gba_disassembler_t* ctx,uint32_t opcode);
void gba_disassembler_arm_branch_and_branch_link(gba_disassembler_t* ctx,uint32_t opcode);

void gba_disassembler_arm_swi(gba_disassembler_t* ctx,uint32_t opcode);

void gba_disassembler_arm_undefined(gba_disassembler_t* ctx);


void gba_disassembler_thumb_move_shifted_register(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_add_subtract(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_mov_cmp_add_sub_immediate(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_alu_operations(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_hi_register_and_branch_exchange(gba_disassembler_t* ctx,uint16_t opcode);

void gba_disassembler_thumb_pc_relative_load(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_load_store_with_register_offset(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_load_store_sign_extented_byte_halfword(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_load_store_with_immediate_offset(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_load_store_halfword(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_sp_relative_load_store(gba_disassembler_t* ctx,uint16_t opcode);

void gba_disassembler_thumb_load_address(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_add_offset_to_stack_pointer(gba_disassembler_t* ctx,uint16_t opcode);

void gba_disassembler_thumb_push_pop_registers(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_multiple_load_store(gba_disassembler_t* ctx,uint16_t opcode);

void gba_disassembler_thumb_conditional_branch(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_swi(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_unconditional_branch(gba_disassembler_t* ctx,uint16_t opcode);
void gba_disassembler_thumb_long_branch_with_link(gba_disassembler_t* ctx,uint16_t opcode);

void gba_disassembler_thumb_undefined(gba_disassembler_t* ctx);

#ifdef __cplusplus
}
#endif