#include "arm.h"
#include "cpu.h"
#include "gba.h"
#include "multiplication.h"

gba_cpu_arm_callback_t gba_cpu_arm_table[4096] = {NULL};
uint8_t gba_arm_category[4096] = {0};



static inline __attribute__((always_inline))
void gba_cpu_arm_dp_core(gba_cpu_t* cpu,uint32_t opcode,uint8_t op,bool sf,bool imm,bool sr,uint8_t st){
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    uint32_t op1 = cpu->r[rn];
    uint32_t op2 = 0;
    bool carry = cpu->cpsr & gba_cpu_carry_flag;

    if(imm){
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

        uint8_t shift = 0x00;

        if(sr){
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
        
        switch(st){
            case gba_cpu_logical_shift_left:
                op2 = gba_cpu_lsl(op2,shift,carry);
                break;
            case gba_cpu_logical_shift_right:
                op2 = gba_cpu_lsr(op2,(!sr && !shift) ? 32 : shift,carry);
                break;
            case gba_cpu_arithmetic_shift_right:
                op2 = gba_cpu_asr(op2,(!sr && !shift) ? 32 : shift,carry);
                break;
            case gba_cpu_rotate_shift_right:
                op2 = (!sr && !shift) ? gba_cpu_rrx(op2,carry) : gba_cpu_ror(op2,shift,carry);
                break;
        }
    }

    switch(op){
        case gba_cpu_and_operation:{
            uint32_t result = op1 & op2;
            if(sf){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_eor_operation:{
            uint32_t result = op1 ^ op2;
            if(sf){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_sub_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(op1,~op2,1,sf);
            break;
        }
        case gba_cpu_rsb_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(op2,~op1,1,sf);
            break;
        }
        case gba_cpu_add_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(op1,op2,0,sf);
            break;
        }
        case gba_cpu_adc_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(op1,op2,cpu->cpsr & gba_cpu_carry_flag,sf);
            break;
        }
        case gba_cpu_sbc_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(op1,~op2,cpu->cpsr & gba_cpu_carry_flag,sf);
            break;
        }
        case gba_cpu_rsc_operation:{
            cpu->r[rd] = gba_cpu_alu_arithmetic(op2,~op1,cpu->cpsr & gba_cpu_carry_flag,sf);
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
            gba_cpu_alu_arithmetic(op1,~op2,1,true);
            break;
        }
        case gba_cpu_cmn_operation:{
            gba_cpu_alu_arithmetic(op1,op2,0,true);
            break;
        }
        case gba_cpu_orr_operation:{
            uint32_t result = op1 | op2;
            if(sf){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_mov_operation:{
            if(sf){
                gba_cpu_set_logical_flag(op2,carry);
            }
            cpu->r[rd] = op2;
            break;
        }
        case gba_cpu_bic_operation:{
            uint32_t result = op1 & ~op2;
            if(sf){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
        case gba_cpu_mvn_operation:{
            uint32_t result = ~op2;
            if(sf){
                gba_cpu_set_logical_flag(result,carry);
            }
            cpu->r[rd] = result;
            break;
        }
    }

    if(rd == 15){
        uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;
        if(sf && mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
            gba_cpu_set_cpsr(cpu,cpu->spsr[gba_cpu_mode_bank[mode]]);
        }
        if(op < gba_cpu_tst_operation || op > gba_cpu_cmn_operation){
            cpu->pipeline.reload = true;
        }
    }
}

#define gba_cpu_arm_dp_define(op,sf,imm,sr,st)\
    static void gba_cpu_arm_dp_##op##_##sf##_##imm##_##sr##_##st(gba_cpu_t* cpu,uint32_t opcode){\
        gba_cpu_arm_dp_core(cpu,opcode,op,sf,imm,sr,st);\
    }

#define gba_cpu_arm_dp_set(op,sf,imm,sr,st)\
    gba_cpu_arm_dp_table[op][sf][imm][sr][st] = gba_cpu_arm_dp_##op##_##sf##_##imm##_##sr##_##st;

#define gba_cpu_arm_dp_operation_op2_immediate(x,op,sf)\
    x(op,sf,1,0,0)\

#define gba_cpu_arm_dp_operation_op2_register(x,op,sf,sr)\
    x(op,sf,0,sr,0)\
    x(op,sf,0,sr,1)\
    x(op,sf,0,sr,2)\
    x(op,sf,0,sr,3)

#define gba_cpu_arm_dp_operation(x,op)\
    gba_cpu_arm_dp_operation_op2_immediate(x,op,0)\
    gba_cpu_arm_dp_operation_op2_immediate(x,op,1)\
    gba_cpu_arm_dp_operation_op2_register(x,op,0,0)\
    gba_cpu_arm_dp_operation_op2_register(x,op,1,0)\
    gba_cpu_arm_dp_operation_op2_register(x,op,0,1)\
    gba_cpu_arm_dp_operation_op2_register(x,op,1,1)

#define gba_cpu_arm_dp_operation_s(x,op)\
    gba_cpu_arm_dp_operation_op2_immediate(x,op,1)\
    gba_cpu_arm_dp_operation_op2_register(x,op,1,0)\
    gba_cpu_arm_dp_operation_op2_register(x,op,1,1)

#define gba_cpu_arm_dp_all(x)\
    gba_cpu_arm_dp_operation(x,0)\
    gba_cpu_arm_dp_operation(x,1)\
    gba_cpu_arm_dp_operation(x,2)\
    gba_cpu_arm_dp_operation(x,3)\
    gba_cpu_arm_dp_operation(x,4)\
    gba_cpu_arm_dp_operation(x,5)\
    gba_cpu_arm_dp_operation(x,6)\
    gba_cpu_arm_dp_operation(x,7)\
    gba_cpu_arm_dp_operation_s(x,8)\
    gba_cpu_arm_dp_operation_s(x,9)\
    gba_cpu_arm_dp_operation_s(x,10)\
    gba_cpu_arm_dp_operation_s(x,11)\
    gba_cpu_arm_dp_operation(x,12)\
    gba_cpu_arm_dp_operation(x,13)\
    gba_cpu_arm_dp_operation(x,14)\
    gba_cpu_arm_dp_operation(x,15)



static inline __attribute__((always_inline))
void gba_cpu_arm_sdt_core(gba_cpu_t* cpu,uint32_t opcode,bool i,bool p,bool u,bool b,bool w,bool l,uint8_t st){
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;

    uint32_t offset = 0;

    if(i){
        // R15 must not be specified as the register offset (Rm)
        uint8_t rm = opcode & 15;
        offset = cpu->r[rm];

        uint8_t shift = (opcode >> 7) & 31;

        bool carry = cpu->cpsr & gba_cpu_carry_flag;

        switch(st){
            case gba_cpu_logical_shift_left:
                offset = gba_cpu_lsl(offset,shift,carry);
                break;
            case gba_cpu_logical_shift_right:
                offset = gba_cpu_lsr(offset,!shift ? 32 : shift,carry);
                break;
            case gba_cpu_arithmetic_shift_right:
                offset = gba_cpu_asr(offset,!shift ? 32 : shift,carry);
                break;
            case gba_cpu_rotate_shift_right:
                offset = !shift ? gba_cpu_rrx(offset,carry) : gba_cpu_ror(offset,shift,carry);
                break;
        }
    }
    else{
        offset = opcode & 0x00000FFF;
    }

    // When using R15 as the base register you must remember it contains an address 8 bytes on
    // from the address of the current instruction
    uint32_t address = cpu->r[rn];

    if(!u) offset = -offset;

    if(p) address += offset;

    // LDR
    if(l){
        uint32_t value = 0;

        if(b){
            value = gba_cpu_read_byte(cpu,address,false);
        }
        else{
            value = gba_cpu_read_word_rotate(cpu,address,false);
        }

        gba_cpu_idle_cycle(cpu);

        if(w || !p) cpu->r[rn] += offset;

        cpu->r[rd] = value;
    }
    // STR
    else{
        // When R15 is the source register (Rd) of a register store (STR) instruction, the stored
        // value will be address of the instruction plus 12.
        uint32_t value = cpu->r[rd] + (rd == 15 ? 4 : 0);

        if(b){
            gba_cpu_write_byte(cpu,value,address,false);
        }
        else{
            gba_cpu_write_word(cpu,value,address,false);
        }

        if(w || !p) cpu->r[rn] += offset;
    }

    if((rd == 15 && l) || (rn == 15 && (w || !p))){
        cpu->pipeline.reload = true;
    }
}

#define gba_cpu_arm_sdt_define(i,p,u,b,w,l,st)\
    static void gba_cpu_arm_sdt_##i##p##u##b##w##l##_##st(gba_cpu_t* cpu,uint32_t opcode){\
        gba_cpu_arm_sdt_core(cpu,opcode,i,p,u,b,w,l,st);\
    }

#define gba_cpu_arm_sdt_ptr(i,p,u,b,w,l,st)\
    gba_cpu_arm_sdt_##i##p##u##b##w##l##_##st,

#define gba_cpu_arm_sdti_l0(x) gba_cpu_arm_sdti_l1(x,0) gba_cpu_arm_sdti_l1(x,1)
#define gba_cpu_arm_sdti_l1(x,p) gba_cpu_arm_sdti_l2(x,p,0) gba_cpu_arm_sdti_l2(x,p,1)
#define gba_cpu_arm_sdti_l2(x,p,u) gba_cpu_arm_sdti_l3(x,p,u,0) gba_cpu_arm_sdti_l3(x,p,u,1)
#define gba_cpu_arm_sdti_l3(x,p,u,b) gba_cpu_arm_sdti_l4(x,p,u,b,0) gba_cpu_arm_sdti_l4(x,p,u,b,1)
#define gba_cpu_arm_sdti_l4(x,p,u,b,w) x(0,p,u,b,w,0,0) x(0,p,u,b,w,1,0)
#define gba_cpu_arm_sdti_all(x) gba_cpu_arm_sdti_l0(x)

#define gba_cpu_arm_sdtr_l0(x) gba_cpu_arm_sdtr_l1(x,0) gba_cpu_arm_sdtr_l1(x,1)
#define gba_cpu_arm_sdtr_l1(x,p) gba_cpu_arm_sdtr_l2(x,p,0) gba_cpu_arm_sdtr_l2(x,p,1)
#define gba_cpu_arm_sdtr_l2(x,p,u) gba_cpu_arm_sdtr_l3(x,p,u,0) gba_cpu_arm_sdtr_l3(x,p,u,1)
#define gba_cpu_arm_sdtr_l3(x,p,u,b) gba_cpu_arm_sdtr_l4(x,p,u,b,0) gba_cpu_arm_sdtr_l4(x,p,u,b,1)
#define gba_cpu_arm_sdtr_l4(x,p,u,b,w) gba_cpu_arm_sdtr_l5(x,p,u,b,w,0) gba_cpu_arm_sdtr_l5(x,p,u,b,w,1)
#define gba_cpu_arm_sdtr_l5(x,p,u,b,w,l) x(1,p,u,b,w,l,0) x(1,p,u,b,w,l,1) x(1,p,u,b,w,l,2) x(1,p,u,b,w,l,3)
#define gba_cpu_arm_sdtr_all(x) gba_cpu_arm_sdtr_l0(x)



static inline __attribute__((always_inline))
void gba_cpu_arm_bdt_core(gba_cpu_t* cpu,uint32_t opcode,bool p,bool u,bool s,bool w,bool l){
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

    uint32_t write_back_address = address + (u ? bytes : -bytes);

    if(u){
        if(p) address += 4;
    }
    else{
        address -= bytes;
        if(!p) address += 4;
    }


    bool r15_in_list = list & (1 << 15);

    uint8_t mode = cpu->cpsr & gba_cpu_mode_flag;

    if(s && (!r15_in_list || !l)){
        gba_cpu_set_mode(cpu,gba_cpu_user_mode);
    }

    if(l){
        //A LDM will always overwrite the updated base if the base is in the list.
        if(w) cpu->r[rn] = write_back_address;

        int i = __builtin_ctz(list); list &= list - 1;
        cpu->r[i] = gba_cpu_read_word(cpu,address,false);
        address += 4;

        while(list){
            i = __builtin_ctz(list); list &= list - 1;
            cpu->r[i] = gba_cpu_read_word(cpu,address,true);
            address += 4;
        }

        gba_cpu_idle_cycle(cpu);
    }
    else{
        int i = __builtin_ctz(list); list &= list - 1;
        gba_cpu_write_word(cpu,cpu->r[i] + ((i == 15) ? 4 : 0),address,false);
        address += 4;

        if(w) cpu->r[rn] = write_back_address;

        while(list){
            int i = __builtin_ctz(list); list &= list - 1;
            gba_cpu_write_word(cpu,cpu->r[i] + ((i == 15) ? 4 : 0),address,true);
            address += 4;
        }
    }

    if(l && s && r15_in_list && mode != gba_cpu_user_mode && mode != gba_cpu_system_mode){
        gba_cpu_set_cpsr(cpu,cpu->spsr[gba_cpu_mode_bank[mode]]);
    }
    else{
        gba_cpu_set_mode(cpu,mode);
    }

    if((r15_in_list && l) || (rn == 15 && w)){
        cpu->pipeline.reload = true;
    }
}

#define gba_cpu_arm_bdt_define(p,u,s,w,l)\
    static void gba_cpu_arm_bdt_##p##u##s##w##l(gba_cpu_t* cpu,uint32_t opcode){\
        gba_cpu_arm_bdt_core(cpu,opcode,p,u,s,w,l);\
    }
#define gba_cpu_arm_bdt_ptr(p,u,s,w,l)\
    gba_cpu_arm_bdt_##p##u##s##w##l,

#define gba_cpu_arm_bdt_l0(x) gba_cpu_arm_bdt_l1(x,0) gba_cpu_arm_bdt_l1(x,1)
#define gba_cpu_arm_bdt_l1(x,p) gba_cpu_arm_bdt_l2(x,p,0) gba_cpu_arm_bdt_l2(x,p,1)
#define gba_cpu_arm_bdt_l2(x,p,u) gba_cpu_arm_bdt_l3(x,p,u,0) gba_cpu_arm_bdt_l3(x,p,u,1)
#define gba_cpu_arm_bdt_l3(x,p,u,s) gba_cpu_arm_bdt_l4(x,p,u,s,0) gba_cpu_arm_bdt_l4(x,p,u,s,1)
#define gba_cpu_arm_bdt_l4(x,p,u,s,w) x(p,u,s,w,0) x(p,u,s,w,1)
#define gba_cpu_arm_bdt_all(x) gba_cpu_arm_bdt_l0(x)



static inline __attribute__((always_inline))
void gba_cpu_arm_hdt_core(gba_cpu_t* cpu,uint32_t opcode,bool p,bool u,bool i,bool w,bool l,uint8_t o){
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;

    uint32_t offset = 0;

    if(i){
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

    if(!u) offset = -offset;

    if(p) address += offset;

    if(l){
        uint32_t value = 0;

        switch(o){
            //LDRH
            case 1: value = gba_cpu_read_halfword_rotate(cpu,address,false); break;
            //LDRSB
            case 2: value = gba_cpu_read_signed_byte(cpu,address,false); break;
            //LDRSH
            case 3: value = gba_cpu_read_signed_halfword(cpu,address,false); break;
        }

        gba_cpu_idle_cycle(cpu);
        
        if(w || !p) cpu->r[rn] += offset + ((rn == 15) ? 4 : 0);

        cpu->r[rd] = value;
    }
    else{
        // When R15 is the source register (Rd) of a Half-word store (STRH) instruction, the
        // stored address will be address of the instruction plus 12.
        uint32_t value = cpu->r[rd] + ((rd == 15) ? 4 : 0);

        switch(o){
            //STRH
            case 1: gba_cpu_write_halfword(cpu,value,address,false); break;
            //STRSB
            case 2: gba_cpu_write_byte(cpu,value,address,false); break;
            //STRSH
            case 3: gba_cpu_write_halfword(cpu,value,address,false); break;
        }

        if(w || !p) cpu->r[rn] += offset + ((rn == 15) ? 4 : 0);
    }

    if((rd == 15 && l) || (rn == 15 && (w || !p))){
        cpu->pipeline.reload = true;
    }
}

#define gba_cpu_arm_hdt_define(p,u,i,w,l,o)\
    static void gba_cpu_arm_hdt_##p##u##i##w##l##_##o(gba_cpu_t* cpu,uint32_t opcode){\
        gba_cpu_arm_hdt_core(cpu,opcode,p,u,i,w,l,o);\
    }

#define gba_cpu_arm_hdt_ptr(p,u,i,w,l,o)\
    gba_cpu_arm_hdt_##p##u##i##w##l##_##o,

#define gba_cpu_arm_hdt_l0(x) gba_cpu_arm_hdt_l1(x,0) gba_cpu_arm_hdt_l1(x,1)
#define gba_cpu_arm_hdt_l1(x,p) gba_cpu_arm_hdt_l2(x,p,0) gba_cpu_arm_hdt_l2(x,p,1)
#define gba_cpu_arm_hdt_l2(x,p,u) gba_cpu_arm_hdt_l3(x,p,u,0) gba_cpu_arm_hdt_l3(x,p,u,1)
#define gba_cpu_arm_hdt_l3(x,p,u,i) gba_cpu_arm_hdt_l4(x,p,u,i,0) gba_cpu_arm_hdt_l4(x,p,u,i,1)
#define gba_cpu_arm_hdt_l4(x,p,u,i,w) gba_cpu_arm_hdt_l5(x,p,u,i,w,0) gba_cpu_arm_hdt_l5(x,p,u,i,w,1)
#define gba_cpu_arm_hdt_l5(x,p,u,i,w,l) x(p,u,i,w,l,1) x(p,u,i,w,l,2) x(p,u,i,w,l,3)
#define gba_cpu_arm_hdt_all(x) gba_cpu_arm_hdt_l0(x)



gba_cpu_arm_dp_all(gba_cpu_arm_dp_define)
gba_cpu_arm_sdti_all(gba_cpu_arm_sdt_define)
gba_cpu_arm_sdtr_all(gba_cpu_arm_sdt_define)
gba_cpu_arm_bdt_all(gba_cpu_arm_bdt_define)
gba_cpu_arm_hdt_all(gba_cpu_arm_hdt_define)



void gba_init_arm_table(){
    
    for(int i = 0; i < 4096; ++i){
        gba_cpu_arm_table[i] = gba_cpu_arm_undefined;
        gba_arm_category[i] = gba_arm_undefined;
    }
    
    // Data Processing
    // ----_00xx_xxxx_----_----_----_xxxx_----
    gba_cpu_arm_callback_t gba_cpu_arm_dp_table[16][2][2][2][4] = {NULL};
    gba_cpu_arm_dp_all(gba_cpu_arm_dp_set);

    for(uint8_t op = 0; op < 16; ++op){
        for(uint8_t sf = 0; sf < 2; ++sf){

            if(!sf && op >= 8 && op <= 11) continue;

            for(uint8_t n = 0; n < 16; ++n){
                int index = (1 << 9) | (op << 5) | (sf << 4) | n;

                gba_cpu_arm_table[index] = gba_cpu_arm_dp_table[op][sf][1][0][0];
                gba_arm_category[index] = gba_arm_data_processing;
            }

            for(uint8_t st = 0; st < 4; ++st){
                int index = (op << 5) | (sf << 4) | (st << 1);

                gba_cpu_arm_table[index | 0] = gba_cpu_arm_dp_table[op][sf][0][0][st];
                gba_arm_category[index | 0] = gba_arm_data_processing;

                gba_cpu_arm_table[index | 8] = gba_cpu_arm_dp_table[op][sf][0][0][st];
                gba_arm_category[index | 8] = gba_arm_data_processing;

                gba_cpu_arm_table[index | 1] = gba_cpu_arm_dp_table[op][sf][0][1][st];
                gba_arm_category[index | 1] = gba_arm_data_processing;
                
            }
        }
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
    // ----_0000_00xx_----_----_----_1001_----
    for(int i = 0; i <= 0x03; ++i){
        gba_arm_category[(i << 0x04) | 0x09] = gba_arm_multiply;
    }
    gba_cpu_arm_table[0x09] = gba_cpu_arm_mul;
    gba_cpu_arm_table[0x19] = gba_cpu_arm_mul_s;
    gba_cpu_arm_table[0x29] = gba_cpu_arm_mula;
    gba_cpu_arm_table[0x39] = gba_cpu_arm_mula_s;

    
    //Multiply Long
    // ----_0000_1xxx_----_----_----_1001_----
    for(int i = 0; i <= 0x07; ++i){
        gba_arm_category[0x80 | (i << 0x04) | 0x09] = gba_arm_multiply_long;
    }
    gba_cpu_arm_table[0x89] = gba_cpu_arm_umull;
    gba_cpu_arm_table[0x99] = gba_cpu_arm_umull_s;
    gba_cpu_arm_table[0xA9] = gba_cpu_arm_umlal;
    gba_cpu_arm_table[0xB9] = gba_cpu_arm_umlal_s;
    gba_cpu_arm_table[0xC9] = gba_cpu_arm_smull;
    gba_cpu_arm_table[0xD9] = gba_cpu_arm_smull_s;
    gba_cpu_arm_table[0xE9] = gba_cpu_arm_smlal;
    gba_cpu_arm_table[0xF9] = gba_cpu_arm_smlal_s;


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


    // Halfword Data Transfer
    // ----_000x_xxxx_----_----_----_1xx1_----
    gba_cpu_arm_callback_t gba_cpu_arm_hdt_table[96] = {
        gba_cpu_arm_hdt_all(gba_cpu_arm_hdt_ptr)
    };
    uint8_t i = 0;
    for(uint8_t h = 0; h < 32; ++h){
        for(uint8_t l = 1; l < 4; ++l){
            int index = (h << 4) | (l << 1) | 0x09;
            gba_cpu_arm_table[index] = gba_cpu_arm_hdt_table[i++];
            gba_arm_category[index] = gba_arm_halfword_data_transfer;
        }
    }

    // Single Data Transfer Immediate
    // ----_010x_xxxx_----_----_----_xxxx_----
    gba_cpu_arm_callback_t gba_cpu_arm_sdti_table[32] = {
        gba_cpu_arm_sdti_all(gba_cpu_arm_sdt_ptr)
    };
    for(uint8_t i = 0; i < 32; ++i){
        for(uint8_t n = 0; n < 16; ++n){
            int index = 0x400 | (i << 4) | n;
            gba_cpu_arm_table[index] = gba_cpu_arm_sdti_table[i];
            gba_arm_category[index] = gba_arm_single_data_transfer;
        }
    }

    // Single Data Transfer Register
    // ----_011x_xxxx_----_----_----_xxx0_----
    gba_cpu_arm_callback_t gba_cpu_arm_sdtr_table[128] = {
        gba_cpu_arm_sdtr_all(gba_cpu_arm_sdt_ptr)
    };
    for(uint8_t i = 0; i < 128; ++i){
        int index = 0x600 | ((i & 0x7C) << 0x02) | ((i & 0x03) << 0x01);

        gba_cpu_arm_table[index] = gba_cpu_arm_sdtr_table[i];
        gba_arm_category[index] = gba_arm_single_data_transfer;

        gba_cpu_arm_table[index | 0x08] = gba_cpu_arm_sdtr_table[i];
        gba_arm_category[index | 0x08] = gba_arm_single_data_transfer;
    }


    // Block Data Transfer
    // ----_100x_xxxx_----_----_----_xxxx_----
    gba_cpu_arm_callback_t gba_cpu_arm_bdt_table[32] = {
        gba_cpu_arm_bdt_all(gba_cpu_arm_bdt_ptr)
    };
    for(uint8_t i = 0; i < 32; ++i){
        for(uint8_t n = 0; n < 16; ++n){
            int index = 0x800 | (i << 4) | n;
            gba_cpu_arm_table[index] = gba_cpu_arm_bdt_table[i];
            gba_arm_category[index] = gba_arm_block_data_transfer;
        }
    }

    // Branch and Branch Link
    // ----_101x_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0x1FF; ++i){
        gba_arm_category[0xA00 | i] = gba_arm_branch_and_branch_link;
    }
    // Branch
    // ----_1010_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0xFF; ++i){
        gba_cpu_arm_table[0xA00 | i] = gba_cpu_arm_branch;
    }
    // Branch Link
    // ----_1011_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0xFF; ++i){
        gba_cpu_arm_table[0xB00 | i] = gba_cpu_arm_branch_link;
    }


    // SWI
    // ----_1111_xxxx_----_----_----_xxxx_----
    for(int i = 0; i <= 0xFF; ++i){
        int index = 0xF00 | i;
        gba_cpu_arm_table[index] = gba_cpu_arm_swi;
        gba_arm_category[index] = gba_arm_swi;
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



static inline __attribute__((always_inline))
void gba_cpu_arm_multiply_core(gba_cpu_t* cpu,uint32_t opcode,bool acc){
    uint8_t rd = (opcode >> 16) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;

    uint32_t result = cpu->r[rm] * cpu->r[rs];
    uint8_t cycles = 0;

    if(acc){
        ++cycles;
        uint8_t rn = (opcode >> 12) & 15;
        result += cpu->r[rn];
    }

   cycles += gba_cpu_multiply_cycles(cpu->r[rs],1);

    gba_cpu_multiply_cycle(cpu,cycles);

    if(rd != 15){
        cpu->r[rd] = result;
    }
}

void gba_cpu_arm_mul(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_core(cpu,opcode,0);
}

void gba_cpu_arm_mula(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_core(cpu,opcode,1);
}


static inline __attribute__((always_inline))
void gba_cpu_arm_multiply_s_core(gba_cpu_t* cpu,uint32_t opcode,bool acc){
    uint8_t rd = (opcode >> 16) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;

    gba_multi_output_t output = {0};

    if(acc){
        gba_cpu_idle_cycle(cpu);
        uint8_t rn = (opcode >> 12) & 15;
        output = gba_mula(cpu->r[rm],cpu->r[rs],cpu->r[rn]);
    }
    else{
        output = gba_mul(cpu->r[rm],cpu->r[rs]);
    }

    gba_cpu_multiply_cycle(cpu,output.cycles);

    gba_cpu_set_flag(gba_cpu_zero_flag,!output.result);
    gba_cpu_set_flag(gba_cpu_negative_flag,emu_bit(output.result,31));
    gba_cpu_set_flag(gba_cpu_carry_flag,output.carry);

    if(rd != 15){
        cpu->r[rd] = output.result;
    }
}

void gba_cpu_arm_mul_s(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_s_core(cpu,opcode,0);
}

void gba_cpu_arm_mula_s(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_s_core(cpu,opcode,1);
}


static inline __attribute__((always_inline))
void gba_cpu_arm_multiply_long_core(gba_cpu_t* cpu,uint32_t opcode,bool sign,bool acc){
    uint8_t rdhi = (opcode >> 16) & 15;
    uint8_t rdlo = (opcode >> 12) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;
    
    uint64_t result = 0;
    uint8_t cycles = 1;

    if(sign){
        result = (int64_t)(int32_t)cpu->r[rm] * (int64_t)(int32_t)cpu->r[rs];
    }
    else{
        result = (uint64_t)cpu->r[rm] * (uint64_t)cpu->r[rs];
    }

    if(acc){
        ++cycles;
        result += ((uint64_t)cpu->r[rdhi] << 32) | ((uint64_t)cpu->r[rdlo] << 0);
    }

    cycles += gba_cpu_multiply_cycles(cpu->r[rs],sign);

    gba_cpu_multiply_cycle(cpu,cycles);

    if(rdlo != 15){
        cpu->r[rdlo] = result;
    }
    if(rdhi != 15){
        cpu->r[rdhi] = result >> 32;
    }
}

void gba_cpu_arm_umull(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_core(cpu,opcode,0,0);
}

void gba_cpu_arm_umlal(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_core(cpu,opcode,0,1);
}

void gba_cpu_arm_smull(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_core(cpu,opcode,1,0);
}

void gba_cpu_arm_smlal(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_core(cpu,opcode,1,1);
}


static inline __attribute__((always_inline))
void gba_cpu_arm_multiply_long_s_core(gba_cpu_t* cpu,uint32_t opcode,bool sign,bool acc){
    uint8_t rdhi = (opcode >> 16) & 15;
    uint8_t rdlo = (opcode >> 12) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;
    
    gba_multi_output_t output = {0};
    uint8_t cycles = 1;

    if(acc){
        ++cycles;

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

    cycles += output.cycles;

    gba_cpu_multiply_cycle(cpu,cycles);

    gba_cpu_set_flag(gba_cpu_zero_flag,!output.result);
    gba_cpu_set_flag(gba_cpu_negative_flag,emu_bit(output.result,63));
    gba_cpu_set_flag(gba_cpu_carry_flag,output.carry);

    if(rdlo != 15){
        cpu->r[rdlo] = output.result;
    }
    if(rdhi != 15){
        cpu->r[rdhi] = output.result >> 32;
    }
}

void gba_cpu_arm_umull_s(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_s_core(cpu,opcode,0,0);
}

void gba_cpu_arm_umlal_s(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_s_core(cpu,opcode,0,1);
}

void gba_cpu_arm_smull_s(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_s_core(cpu,opcode,1,0);
}

void gba_cpu_arm_smlal_s(gba_cpu_t* cpu,uint32_t opcode){
    gba_cpu_arm_multiply_long_s_core(cpu,opcode,1,1);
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
        read = gba_cpu_read_byte(cpu,address,false);

        gba_cpu_write_byte(cpu,write,address,false);
    }
    else{
        read = gba_cpu_read_word_rotate(cpu,address,false);

        gba_cpu_write_word(cpu,write,address,false);
    }

    cpu->gba->memory.bus_locked = false;

    gba_cpu_idle_cycle(cpu);

    cpu->r[rd] = read;

    if(rd == 15){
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

void gba_cpu_arm_branch(gba_cpu_t* cpu,uint32_t opcode){
    uint32_t offset = opcode & 0x00FFFFFF;

    if(offset & 0x00800000) offset |= 0xFF000000;

    offset <<= 2;

    cpu->r[15] += offset;

    cpu->pipeline.reload = true;
}

void gba_cpu_arm_branch_link(gba_cpu_t* cpu,uint32_t opcode){
    uint32_t offset = opcode & 0x00FFFFFF;

    if(offset & 0x00800000) offset |= 0xFF000000;

    offset <<= 2;

    cpu->r[14] = cpu->pipeline.decode.address;

    cpu->r[15] += offset;

    cpu->pipeline.reload = true;
}


void gba_cpu_arm_swi(gba_cpu_t* cpu,uint32_t opcode){
    emu_unused(opcode);

    cpu->spsr[gba_cpu_supervisor_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_supervisor_mode);

    cpu->r[14] = cpu->r[15] - 4;

    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_software_interrupt_vector;

    cpu->pipeline.reload = true;
}


void gba_cpu_arm_undefined(gba_cpu_t* cpu,uint32_t opcode){
    emu_unused(opcode);

    gba_cpu_idle_cycle(cpu);

    cpu->spsr[gba_cpu_undefined_bank] = cpu->cpsr | 0x10;

    gba_cpu_set_mode(cpu,gba_cpu_undefined_mode);

    cpu->r[14] = cpu->r[15] - 4;

    cpu->cpsr |= gba_cpu_irq_flag;

    cpu->r[15] = gba_cpu_undefined_vector;

    cpu->pipeline.reload = true;
}
