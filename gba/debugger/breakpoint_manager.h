#pragma once

#include "../utils.h"

typedef struct _gba_cpu_t gba_cpu_t;

typedef enum _gba_breakpoint_flags_t {
    gba_breakpoint_execution_flag = 0x01,
    gba_breakpoint_write_flag = 0x02,
    gba_breakpoint_read_flag = 0x04,
} gba_breakpoint_flags_t;

typedef struct _gba_breakpoint_t {
    bool enabled;
    uint8_t memory_type;
    uint32_t flags;
    size_t address;
    struct _gba_breakpoint_t* next;
} gba_breakpoint_t;

typedef struct _gba_breakpoint_manager_t {
    gba_t* gba;

    bool enabled;
    uint32_t last_check_address;

    gba_breakpoint_t* breakpoints;
} gba_breakpoint_manager_t;


typedef struct _gba_predict_access_t {
    uint32_t address;
    uint8_t size;
    bool write;
} gba_predict_access_t;


#ifdef __cplusplus
extern "C" {
#endif

void gba_breakpoint_manager_init(gba_breakpoint_manager_t* breakpoint_mananger,gba_t* gba);

bool gba_breakpoint_manager_check(gba_breakpoint_manager_t* breakpoint_manager);

void gba_breakpoint_manager_enable(gba_t* gba,bool enabled);

void gba_breakpoint_manager_add(gba_t* gba,gba_breakpoint_t* breakpoint);
void gba_breakpoint_manager_remove(gba_t* gba,gba_breakpoint_t* breakpoint);
void gba_breakpoint_manager_clear(gba_t* gba);

void gba_breakpoint_manager_reset(gba_breakpoint_manager_t* breakpoint_manager);


void gba_predict_ajust_access(gba_t* gba,gba_predict_access_t* access);

int gba_predict_arm_single_data_swap(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_arm_single_data_transfer(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_arm_block_data_transfer(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_arm_halfword_data_transfer(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);

int gba_predict_thumb_pc_relative_load(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_load_store_with_register_offset(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_load_store_sign_extended_byte_halfword(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_load_store_with_immediate_offset(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_load_store_halfword(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_sp_relative_load_store(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_push_pop_registers(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);
int gba_predict_thumb_multiple_load_store(gba_cpu_t* cpu,uint32_t opcode,gba_predict_access_t* access);

#ifdef __cplusplus
}
#endif