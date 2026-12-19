#pragma once

#include "utils.h"

typedef struct _gba_cpu_t gba_cpu_t;

typedef enum _gba_arm_category_t {
    gba_arm_data_processing,
    gba_arm_msr,
    gba_arm_mrs,
    
    gba_arm_multiply,
    gba_arm_multiply_long,

    gba_arm_single_data_swap,
    gba_arm_single_data_transfer,
    gba_arm_block_data_transfer,
    gba_arm_halfword_data_transfer,

    gba_arm_branch_exchange,
    gba_arm_branch_and_branch_link,
    
    gba_arm_swi,

    gba_arm_undefined
} gba_arm_category_t;

typedef void (*gba_cpu_arm_callback_t)(gba_cpu_t*,uint32_t);

extern gba_cpu_arm_callback_t gba_cpu_arm_table[4096];
extern uint8_t gba_arm_category[4096];

#ifdef __cplusplus
extern "C" {
#endif

void gba_init_arm_table();

void gba_cpu_arm_msr(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_mrs(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_mul(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_mula(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_mul_s(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_mula_s(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_umull(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_umlal(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_smull(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_smlal(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_umull_s(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_umlal_s(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_smull_s(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_smlal_s(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_single_data_swap(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_branch_exchange(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_branch(gba_cpu_t* cpu,uint32_t opcode);
void gba_cpu_arm_branch_link(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_swi(gba_cpu_t* cpu,uint32_t opcode);

void gba_cpu_arm_undefined(gba_cpu_t* cpu,uint32_t opcode);

#ifdef _cplusplus
}
#endif