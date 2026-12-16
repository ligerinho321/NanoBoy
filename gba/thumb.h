#pragma once

#include "utils.h"

typedef struct _gba_cpu_t gba_cpu_t;

typedef enum _gba_thumb_category_t {
    gba_thumb_move_shifted_register,
    gba_thumb_add_subtract,
    gba_thumb_mov_cmp_add_sub_immediate,
    gba_thumb_alu_operations,
    gba_thumb_hi_register_and_branch_exchange,

    gba_thumb_pc_relative_load,
    gba_thumb_load_store_with_register_offset,
    gba_thumb_load_store_sign_extended_byte_halfword,
    gba_thumb_load_store_with_immediate_offset,
    gba_thumb_load_store_halfword,
    gba_thumb_sp_relative_load_store,

    gba_thumb_load_address,
    gba_thumb_add_offset_to_stack_pointer,

    gba_thumb_push_pop_registers,
    gba_thumb_multiple_load_store,

    gba_thumb_conditional_branch,
    gba_thumb_swi,
    gba_thumb_unconditional_branch,
    gba_thumb_long_branch_with_link,

    gba_thumb_undefined
} gba_thumb_category_t;

typedef void (*gba_cpu_thumb_callback_t)(gba_cpu_t*,uint16_t);

extern gba_cpu_thumb_callback_t gba_cpu_thumb_table[1024];
extern uint8_t gba_thumb_category[1024];

#ifdef __cplusplus
extern "C" {
#endif

void gba_init_thumb_table();

void gba_cpu_thumb_move_shifted_register_lsl(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_move_shifted_register_lsr(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_move_shifted_register_asr(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_add_subtract_add_register(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_add_subtract_sub_register(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_add_subtract_add_immediate(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_add_subtract_sub_immediate(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_mov_immediate(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_cmp_immediate(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_add_immediate(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_sub_immediate(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_alu_and(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_eor(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_lsl(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_lsr(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_asr(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_adc(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_sbc(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_ror(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_tst(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_neg(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_cmp(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_cmn(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_orr(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_mul(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_bic(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_alu_mvn(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_hi_register_add(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_hi_register_cmp(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_hi_register_mov(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_hi_register_bx(gba_cpu_t* cpu,uint16_t opcode);


void gba_cpu_thumb_pc_relative_load(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_store_with_register_offset_word(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_store_with_register_offset_byte(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_with_register_offset_word(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_with_register_offset_byte(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_store_unsigned_halfword(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_signed_byte(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_unsigned_halfword(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_signed_halfword(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_store_with_immediate_offset_word(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_with_immediate_offset_word(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_store_with_immediate_offset_byte(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_with_immediate_offset_byte(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_load_halfword(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_store_halfword(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_sp_relative_load(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_sp_relative_store(gba_cpu_t* cpu,uint16_t opcode);


void gba_cpu_thumb_load_address_sp(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_load_address_pc(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_sub_offset_to_stack_pointer(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_add_offset_to_stack_pointer(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_push_registers(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_push_registers_ex(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_pop_registers(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_pop_registers_ex(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_multiple_load(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_multiple_store(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_conditional_branch(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_swi(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_unconditional_branch(gba_cpu_t* cpu,uint16_t opcode);
void gba_cpu_thumb_long_branch_with_link(gba_cpu_t* cpu,uint16_t opcode);

void gba_cpu_thumb_undefined(gba_cpu_t* cpu,uint16_t opcode);

#ifdef __cplusplus
}
#endif