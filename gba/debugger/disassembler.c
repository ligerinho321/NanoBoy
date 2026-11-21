#include "disassembler.h"
#include "../arm.h"
#include "../thumb.h"
#include "../gba.h"

#define gba_disassembler_print(src)\
    ctx->len += snprintf(ctx->dst + ctx->len,ctx->cap - ctx->len,src)

#define gba_disassembler_printf(fmt,...)\
    ctx->len += snprintf(ctx->dst + ctx->len,ctx->cap - ctx->len,fmt,__VA_ARGS__)


const char* gba_cond_str[16] = {
    "EQ","NE","CS","CC","MI","PL","VS","VC","HI","LS","GE","LT","GT","LE","",""
};

const char* gba_r_str[16] = {
    "R0","R1","R2","R3","R4","R5","R6","R7","R8","R9","R10","R11","R12","R13","R14","R15"
};

const char* gba_shift_str[4] = {
    "LSL","LSR","ASR","ROR"
};

const char* gba_arm_alu_str[16] = {
    "AND","EOR","SUB","RSB","ADD","ADC","SBC","RSC","TST","TEQ","CMP","CMN","ORR","MOV","BIC","MVN"
};

const char* gba_thumb_alu_str[16] = {
    "AND","EOR","LSL","LSR","ASR","ADC","SBC","ROR","TST","NEG","CMP","CMN","ORR","MUL","BIC","MVN"
};


void gba_disassembler_disassemble(gba_disassembler_t* ctx){

    ctx->len = 0;

    gba_disassembler_printf("%08X: ",ctx->pc);

    if(ctx->gba->cpu.cpsr & gba_cpu_thumb_flag){

        uint16_t opcode = gba_memory_peek_halfword(&ctx->gba->memory,ctx->pc);

        if(ctx->show_byte_code){
            gba_disassembler_printf(
                "%02X %02X          ",
                (opcode >> 0x00) & 0xFF,
                (opcode >> 0x08) & 0xFF
            );
        }

        uint32_t i = (opcode & 0x0000FF80) >> 7;

        switch(gba_thumb_category[i]){
            case gba_thumb_move_shifted_register:
                gba_disassembler_thumb_move_shifted_register(ctx,opcode);
                break;
            case gba_thumb_add_subtract:
                gba_disassembler_thumb_add_subtract(ctx,opcode);
                break;
            case gba_thumb_mov_cmp_add_sub_immediate:
                gba_disassembler_thumb_mov_cmp_add_sub_immediate(ctx,opcode);
                break;
            case gba_thumb_alu_operations:
                gba_disassembler_thumb_alu_operations(ctx,opcode);
                break;
            case gba_thumb_hi_register_and_branch_exchange:
                gba_disassembler_thumb_hi_register_and_branch_exchange(ctx,opcode);
                break;
            case gba_thumb_pc_relative_load:
                gba_disassembler_thumb_pc_relative_load(ctx,opcode);
                break;
            case gba_thumb_load_store_with_register_offset:
                gba_disassembler_thumb_load_store_with_register_offset(ctx,opcode);
                break;
            case gba_thumb_load_store_sign_extended_byte_halfword:
                gba_disassembler_thumb_load_store_sign_extented_byte_halfword(ctx,opcode);
                break;
            case gba_thumb_load_store_with_immediate_offset:
                gba_disassembler_thumb_load_store_with_immediate_offset(ctx,opcode);
                break;
            case gba_thumb_load_store_halfword:
                gba_disassembler_thumb_load_store_halfword(ctx,opcode);
                break;
            case gba_thumb_sp_relative_load_store:
                gba_disassembler_thumb_sp_relative_load_store(ctx,opcode);
                break;
            case gba_thumb_load_address:
                gba_disassembler_thumb_load_address(ctx,opcode);
                break;
            case gba_thumb_add_offset_to_stack_pointer:
                gba_disassembler_thumb_add_offset_to_stack_pointer(ctx,opcode);
                break;
            case gba_thumb_push_pop_registers:
                gba_disassembler_thumb_push_pop_registers(ctx,opcode);
                break;
            case gba_thumb_multiple_load_store:
                gba_disassembler_thumb_multiple_load_store(ctx,opcode);
                break;
            case gba_thumb_conditional_branch:
                gba_disassembler_thumb_conditional_branch(ctx,opcode);
                break;
            case gba_thumb_swi:
                gba_disassembler_thumb_swi(ctx,opcode);
                break;
            case gba_thumb_unconditional_branch:
                gba_disassembler_thumb_unconditional_branch(ctx,opcode);
                break;
            case gba_thumb_long_branch_with_link:
                gba_disassembler_thumb_long_branch_with_link(ctx,opcode);
                break;
            case gba_thumb_undefined:
                gba_disassembler_thumb_undefined(ctx);
                break;
        }

        ctx->pc += 2;

    }else{
        uint32_t opcode = gba_memory_peek_word(&ctx->gba->memory,ctx->pc);

        if(ctx->show_byte_code){
            gba_disassembler_printf(
                "%02X %02X %02X %02X    ",
                (opcode >> 0x00) & 0xFF,
                (opcode >> 0x08) & 0xFF,
                (opcode >> 0x10) & 0xFF,
                (opcode >> 0x18) & 0xFF
            );
        }

        uint32_t i = ((opcode & 0x0FF00000) >> 16) | ((opcode & 0x000000F0) >> 4);

        switch(gba_arm_category[i]){
            case gba_arm_data_processing:
                gba_disassembler_arm_data_processing(ctx,opcode);
                break;
            case gba_arm_msr:
                gba_disassembler_arm_msr(ctx,opcode);
                break;
            case gba_arm_mrs:
                gba_disassembler_arm_mrs(ctx,opcode);
                break;
            case gba_arm_multiply:
                gba_disassembler_arm_multiply(ctx,opcode);
                break;
            case gba_arm_multiply_long:
                gba_disassembler_arm_multiply_long(ctx,opcode);
                break;
            case gba_arm_single_data_swap:
                gba_disassembler_arm_single_data_swap(ctx,opcode);
                break;
            case gba_arm_single_data_transfer:
                gba_disassembler_arm_single_data_transfer(ctx,opcode);
                break;
            case gba_arm_block_data_transfer:
                gba_disassembler_arm_block_data_transfer(ctx,opcode);
                break;
            case gba_arm_halfword_data_transfer:
                gba_disassembler_arm_halfword_data_transfer(ctx,opcode);
                break;
            case gba_arm_branch_exchange:
                gba_disassembler_arm_branch_exchange(ctx,opcode);
                break;
            case gba_arm_branch_and_branch_link:
                gba_disassembler_arm_branch_and_branch_link(ctx,opcode);
                break;
            case gba_arm_swi:
                gba_disassembler_arm_swi(ctx,opcode);
                break;
            case gba_arm_undefined:
                gba_disassembler_arm_undefined(ctx);
                break;
        }

        ctx->pc += 4;
    }

    if(ctx->use_lower_case){
        for(int i = 0; i < ctx->len; ++i){
            ctx->dst[i] = tolower(ctx->dst[i]);
        }
    }
}


static void gba_disassembler_arm_print_shift(gba_disassembler_t* ctx,uint8_t shift_type,uint32_t shift){
    if(!shift){
        if(shift_type == gba_cpu_logical_shift_left){
            gba_disassembler_printf(", %s #0",gba_shift_str[shift_type]);
        }
        else if(shift_type ==  gba_cpu_rotate_shift_right){
            gba_disassembler_print(", RRX");
        }
        else{
            gba_disassembler_printf(", %s #32",gba_shift_str[shift_type]);
        }
    }
    else{
        gba_disassembler_printf(", %s #%u",gba_shift_str[shift_type],shift);
    }
}

static void gba_disassembler_arm_print_list(gba_disassembler_t* ctx,uint16_t list){
    if(!list) return;

    bool first = true;
    int start = -1;
    
    for(int i = 0; i < 16; ++i){

        bool enabled = (list & (1 << i)) != 0;

        if(enabled && start == -1){
            start = i;
        }

        if(start >= 0 && (!enabled || i == 15)){
            
            if(!first){
                gba_disassembler_print(",");
            }

            if(i - start > 1){
                gba_disassembler_printf("%s-%s",gba_r_str[start],gba_r_str[(i != 15) ? i - 1 : 15]);
            }
            else{
                gba_disassembler_printf("%s",gba_r_str[start]);
            }

            first = false;

            start = -1;
        }
    }
}

static void gba_disassembler_thumb_print_list(gba_disassembler_t* ctx,uint8_t list){
    if(!list) return;

    bool first = true;
    int start = -1;

    for(int i = 0; i < 8; ++i){
        bool enabled = (list & (1 << i)) != 0;

        if(enabled && start == -1){
            start = i;
        }

        if(start >= 0 && (!enabled || i == 7)){

            if(!first){
                gba_disassembler_print(",");
            }

            if(i - start > 1){
                gba_disassembler_printf("%s-%s",gba_r_str[start],gba_r_str[(i != 7) ? i - 1 : 7]);
            }
            else{
                gba_disassembler_printf("%s",gba_r_str[start]);
            }

            first = false;
            start = -1;
        }

    }
}


void gba_disassembler_arm_data_processing(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool immediate = (opcode & (1 << 25)) != 0;
    uint8_t operation = (opcode >> 21) & 15;
    bool set_flags = (opcode & (1 << 20)) != 0;
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    
    gba_disassembler_printf("%s%s",gba_arm_alu_str[operation],gba_cond_str[cond]);
    
    if(set_flags && (operation < gba_cpu_tst_operation || operation > gba_cpu_cmn_operation)){
        gba_disassembler_print("S");
    }

    switch(operation){
        case gba_cpu_mov_operation:
        case gba_cpu_mvn_operation:
            gba_disassembler_printf(" %s",gba_r_str[rd]);
            break;
        case gba_cpu_tst_operation:
        case gba_cpu_teq_operation:
        case gba_cpu_cmp_operation:
        case gba_cpu_cmn_operation:
            gba_disassembler_printf(" %s",gba_r_str[rn]);
            break;
        case gba_cpu_and_operation:
        case gba_cpu_eor_operation:
        case gba_cpu_sub_operation:
        case gba_cpu_rsb_operation:
        case gba_cpu_add_operation:
        case gba_cpu_adc_operation:
        case gba_cpu_sbc_operation:
        case gba_cpu_rsc_operation:
        case gba_cpu_orr_operation:
        case gba_cpu_bic_operation:
            gba_disassembler_printf(" %s, %s",gba_r_str[rd],gba_r_str[rn]);
            break;
    }

    if(immediate){
        uint32_t shift = (opcode >> 7) & 30;

        uint32_t op2 = opcode & 255;

        if(shift){
            op2 = (op2 >> shift) | (op2 << (32 - shift));
        }

        gba_disassembler_printf(", #$%02X",op2);
    }
    else{
        uint8_t rm = opcode & 15;

        bool shift_register = (opcode & 16) != 0;

        uint8_t shift_type = (opcode >> 5) & 3;

        uint8_t shift = 0x00;
        
        gba_disassembler_printf(", %s",gba_r_str[rm]);

        if(shift_register){
            uint8_t rs = (opcode >> 8) & 15;

            gba_disassembler_printf(", %s %s",gba_shift_str[shift_type],gba_r_str[rs]);
        }
        else{
            shift = (opcode >> 7) & 31;

            gba_disassembler_arm_print_shift(ctx,shift_type,shift);
        }
    }
}


void gba_disassembler_arm_msr(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool immediate = (opcode & (1 << 25)) != 0;
    bool is_spsr = (opcode & (1 << 22)) != 0;

    gba_disassembler_printf("MSR%s %s",gba_cond_str[cond],is_spsr ? "SPSR" : "CPSR");

    if(opcode & 0xF0000){
        gba_disassembler_print("_");
        if(opcode & (1 << 19)) gba_disassembler_print("F");
        if(opcode & (1 << 18)) gba_disassembler_print("S");
        if(opcode & (1 << 17)) gba_disassembler_print("X");
        if(opcode & (1 << 16)) gba_disassembler_print("C");
    }

    if(immediate){
        uint8_t shift = (opcode >> 7) & 30;

        uint32_t value = opcode & 255;

        if(shift){
            value = (value >> shift) | (value << (32 - shift));
        }

        gba_disassembler_printf(", #$%02X",value);
    }
    else{
        uint8_t rm = opcode & 15;

        gba_disassembler_printf(", %s",gba_r_str[rm]);
    }
}

void gba_disassembler_arm_mrs(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool is_spsr = (opcode & (1 << 22)) != 0;
    uint8_t rd = (opcode >> 12) & 15;

    gba_disassembler_printf("MRS%s %s, %s",gba_cond_str[cond],gba_r_str[rd],is_spsr ? "SPSR" : "CPSR");
}


void gba_disassembler_arm_multiply(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool accumulate = (opcode & (1 << 21)) != 0;
    bool set_flags = (opcode & (1 << 20)) != 0;

    uint8_t rd = (opcode >> 16) & 15;
    uint8_t rn = (opcode >> 12) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;

    gba_disassembler_printf("%s%s%s",accumulate ? "MULA" : "MUL",gba_cond_str[cond],set_flags ? "S" : "");

    gba_disassembler_printf(" %s, %s, %s",gba_r_str[rd],gba_r_str[rm],gba_r_str[rs]);

    if(accumulate){
        gba_disassembler_printf(", %s",gba_r_str[rn]);
    }
}

void gba_disassembler_arm_multiply_long(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    uint8_t operation = (opcode >> 21) & 3;
    bool set_flags = (opcode & (1 << 20)) != 0;

    uint8_t rdhi = (opcode >> 16) & 15;
    uint8_t rdlo = (opcode >> 12) & 15;
    uint8_t rs = (opcode >> 8) & 15;
    uint8_t rm = opcode & 15;

    switch(operation){
        case 0x00: gba_disassembler_print("UMULL"); break;
        case 0x01: gba_disassembler_print("UMLAL"); break;
        case 0x02: gba_disassembler_print("SMULL"); break;
        case 0x03: gba_disassembler_print("SMLAL"); break;
    }

    gba_disassembler_printf("%s%s",gba_cond_str[cond],set_flags ? "S" : "");

    gba_disassembler_printf(" %s, %s, %s, %s",gba_r_str[rdlo],gba_r_str[rdhi],gba_r_str[rm],gba_r_str[rs]);
}


void gba_disassembler_arm_single_data_swap(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool byte = opcode & (1 << 22);
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    uint8_t rm = opcode & 15;

    gba_disassembler_printf(
        "SWP%s%s %s, %s, [%s] [$%08X]",
        gba_cond_str[cond],
        byte ? "B" : "",
        gba_r_str[rd],
        gba_r_str[rm],
        gba_r_str[rn],
        ctx->gba->cpu.r[rn]
    );
}

void gba_disassembler_arm_single_data_transfer(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool offset_register = (opcode & (1 << 25)) != 0;
    bool pre = (opcode & (1 << 24)) != 0;
    bool add_offset = (opcode & (1 << 23)) != 0;
    bool byte = (opcode & (1 << 22)) != 0;
    bool wb = (opcode & (1 << 21)) != 0;
    bool load = (opcode & (1 << 20)) != 0;

    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;

    gba_disassembler_printf(
        "%s%s%s%s %s",
        load ? "LDR" : "STR",
        gba_cond_str[cond],
        byte ? "B" : "",
        (!pre && wb) ? "T" : "",
        gba_r_str[rd]
    );

    const char* sign_str = add_offset ? "+" : "-";
    const char* wb_str = wb ? "!" : "";

    if(offset_register){
        uint8_t rm = opcode & 15;

        uint8_t shift_type = (opcode >> 5) & 3;

        uint8_t shift = (opcode >> 7) & 31;

        if(pre){
            uint32_t offset = ctx->gba->cpu.r[rm];

            bool carry = ctx->gba->cpu.cpsr & gba_cpu_carry_flag;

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

            uint32_t src = ctx->gba->cpu.r[rn] + (add_offset ? offset : -offset);

            gba_disassembler_printf(", [%s, %s%s",gba_r_str[rn],sign_str,gba_r_str[rm]);
            gba_disassembler_arm_print_shift(ctx,shift_type,shift);
            gba_disassembler_printf("]%s [$%08X]",wb_str,src);
        }
        else{
            gba_disassembler_printf(", [%s], %s%s",gba_r_str[rn],sign_str,gba_r_str[rm]);
            gba_disassembler_arm_print_shift(ctx,shift_type,shift);
            gba_disassembler_printf(" [$%08X]",ctx->gba->cpu.r[rn]);
        }
    }
    else{
        uint32_t offset = opcode & 0x00000FFF;

        if(pre){
            if(!offset){
                gba_disassembler_printf(", [%s] [$%08X]",gba_r_str[rn],ctx->gba->cpu.r[rn]);
            }
            else{
                uint32_t src = ctx->gba->cpu.r[rn] + (add_offset ? offset : -offset);

                gba_disassembler_printf(", [%s, %s#$%02X]%s [$%08X]",gba_r_str[rn],sign_str,offset,wb_str,src);
            }
        }
        else{
            gba_disassembler_printf(", [%s], %s#$%02X [$%08X]",gba_r_str[rn],sign_str,offset,ctx->gba->cpu.r[rn]);
        }
    }
}

void gba_disassembler_arm_block_data_transfer(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    uint8_t addressing_mode = (opcode >> 23) & 0x03;
    bool s = (opcode & (1 << 22)) != 0;
    bool wb = (opcode & (1 << 21)) != 0;
    bool load = (opcode & (1 << 20)) != 0;
    uint8_t rn = (opcode >> 16) & 15;
    uint16_t list = opcode & 0xFFFF;

    gba_disassembler_printf("%s%s",load ? "LDM" : "STM",gba_cond_str[cond]);

    switch(addressing_mode){
        case 0x00: gba_disassembler_print("DA"); break;
        case 0x01: gba_disassembler_print("IA"); break;
        case 0x02: gba_disassembler_print("DB"); break;
        case 0x03: gba_disassembler_print("IB"); break;
    }

    gba_disassembler_printf(" %s%s, {",gba_r_str[rn],wb ? "!" : "");
    gba_disassembler_arm_print_list(ctx,list);
    gba_disassembler_printf("}%s",s ? "^" : "");
}

void gba_disassembler_arm_halfword_data_transfer(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    bool pre = (opcode & (1 << 24)) != 0;
    bool add_offset = (opcode & (1 << 23)) != 0;
    bool immediate_offset = (opcode & (1 << 22)) != 0;
    bool wb = (opcode & (1 << 21)) != 0;
    bool load = (opcode & (1 << 20)) != 0;
    uint8_t rn = (opcode >> 16) & 15;
    uint8_t rd = (opcode >> 12) & 15;
    bool s = (opcode & (1 << 6)) != 0;
    bool h = (opcode & (1 << 5)) != 0;

    gba_disassembler_printf(
        "%s%s%s%s %s",
        load ? "LDR" : "STR",
        gba_cond_str[cond],
        s ? "S" : "",
        h ? "H" : "",
        gba_r_str[rd]
    );

    const char* sign_str = add_offset ? "+" : "-";
    const char* wb_str = wb ? "!" : "";

    if(immediate_offset){
        uint32_t offset = ((opcode >> 4) & 0xF0) | (opcode & 0x0F);

        if(pre){
            if(!offset){
                gba_disassembler_printf(", [%s] [$%08X]",gba_r_str[rn],ctx->gba->cpu.r[rn]);
            }
            else{
                uint32_t src = ctx->gba->cpu.r[rn] + (add_offset ? offset : -offset);

                gba_disassembler_printf(", [%s, %s#$%02X]%s [$%08X]",gba_r_str[rn],sign_str,offset,wb_str,src);
            }
        }
        else{
            gba_disassembler_printf(", [%s], %s#$%02X [$%08X]",gba_r_str[rn],sign_str,offset,ctx->gba->cpu.r[rn]);
        }
    }
    else{
        uint8_t rm = opcode & 15;

        if(pre){
            uint32_t offset = ctx->gba->cpu.r[rm];

            uint32_t src = ctx->gba->cpu.r[rn] + (add_offset ? offset : -offset);

            gba_disassembler_printf(", [%s, %s%s]%s [$%08X]",gba_r_str[rn],sign_str,gba_r_str[rm],wb_str,src);
        }
        else{
            gba_disassembler_printf(", [%s], %s%s [$%08X]",gba_r_str[rn],sign_str,gba_r_str[rm],ctx->gba->cpu.r[rn]);
        }
    }
}


void gba_disassembler_arm_branch_exchange(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    uint8_t rn = opcode & 0x0F;
    gba_disassembler_printf("BX%s %s [$%08X]",gba_cond_str[cond],gba_r_str[rn],ctx->gba->cpu.r[rn]);
}

void gba_disassembler_arm_branch_and_branch_link(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;

    bool link = (opcode & (1 << 24)) != 0;

    uint32_t offset = opcode & 0x00FFFFFF;
    
    if(offset & 0x00800000){
        offset |= 0xFF000000;
    }
    
    offset <<= 0x02;

    uint32_t label = ctx->pc + 8 + offset;

    gba_disassembler_printf("%s%s $%08X",link ? "BL" : "B",gba_cond_str[cond],label);
}


void gba_disassembler_arm_swi(gba_disassembler_t* ctx,uint32_t opcode){
    uint8_t cond = opcode >> 28;
    uint32_t comment = opcode & 0x00FFFFFF;
    gba_disassembler_printf("SWI%s $%02X",gba_cond_str[cond],comment);
}


void gba_disassembler_arm_undefined(gba_disassembler_t* ctx){
    gba_unused(ctx);
    gba_disassembler_print("Undefined");
}



void gba_disassembler_thumb_move_shifted_register(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t operation = (opcode >> 11) & 3;
    uint8_t shift = (opcode >> 6) & 31;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    switch(operation){
        case 0x00: gba_disassembler_print("LSL"); break;
        case 0x01: gba_disassembler_print("LSR"); break;
        case 0x02: gba_disassembler_print("ASR"); break;
    }

    gba_disassembler_printf(" %s, %s, #$%02X",gba_r_str[rd],gba_r_str[rs],(operation && !shift) ? 32 : shift);
}

void gba_disassembler_thumb_add_subtract(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t operation = (opcode >> 9) & 3;
    uint8_t rn = (opcode >> 6) & 7;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    switch(operation){
        case 0x00: gba_disassembler_printf("ADD %s, %s, %s",gba_r_str[rd],gba_r_str[rs],gba_r_str[rn]); break;
        case 0x01: gba_disassembler_printf("SUB %s, %s, %s",gba_r_str[rd],gba_r_str[rs],gba_r_str[rn]); break;
        case 0x02: gba_disassembler_printf("ADD %s, %s, #$%02X",gba_r_str[rd],gba_r_str[rs],rn); break;
        case 0x03: gba_disassembler_printf("SUB %s, %s, #$%02X",gba_r_str[rd],gba_r_str[rs],rn); break;
    }
}

void gba_disassembler_thumb_mov_cmp_add_sub_immediate(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t operation = (opcode >> 11) & 3;
    uint8_t rd = (opcode >> 8) & 7;
    uint8_t offset = opcode & 0xFF;

    switch(operation){
        case 0x00: gba_disassembler_print("MOV"); break;
        case 0x01: gba_disassembler_print("CMP"); break;
        case 0x02: gba_disassembler_print("ADD"); break;
        case 0x03: gba_disassembler_print("SUB"); break;
    }

    gba_disassembler_printf(" %s, #$%02X",gba_r_str[rd],offset);
}

void gba_disassembler_thumb_alu_operations(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t operation = (opcode >> 6) & 15;
    uint8_t rs = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    gba_disassembler_printf("%s %s, %s",gba_thumb_alu_str[operation],gba_r_str[rd],gba_r_str[rs]);
}

void gba_disassembler_thumb_hi_register_and_branch_exchange(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t operation = (opcode >> 8) & 3;

    uint8_t rs = (opcode >> 3) & 7;
    if((opcode & (1 << 6)) != 0) rs |= 0x08;

    uint8_t rd = opcode & 7;
    if((opcode & (1 << 7)) != 0) rd |= 0x08;

    switch(operation){
        case 0x00: gba_disassembler_printf("ADD %s, %s",gba_r_str[rd],gba_r_str[rs]); break;
        case 0x01: gba_disassembler_printf("CMP %s, %s",gba_r_str[rd],gba_r_str[rs]); break;
        case 0x02: gba_disassembler_printf("MOV %s, %s",gba_r_str[rd],gba_r_str[rs]); break;
        case 0x03: gba_disassembler_printf("BX %s",gba_r_str[rs]); break;
    }
}


void gba_disassembler_thumb_pc_relative_load(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;

    uint32_t src = (ctx->pc & ~2) + 4 + offset;

    gba_disassembler_printf("LDR %s, [PC, #$%02X] [$%08X]",gba_r_str[rd],offset,src);
}

void gba_disassembler_thumb_load_store_with_register_offset(gba_disassembler_t* ctx,uint16_t opcode){
    bool load = (opcode & (1 << 11)) != 0;
    bool byte = (opcode & (1 << 10)) != 0;
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t src = ctx->gba->cpu.r[rb] + ctx->gba->cpu.r[ro];

    gba_disassembler_printf(
        "%s%s %s, [%s, %s] [$%08X]",
        load ? "LDR" : "STR",
        byte ? "B" : "",
        gba_r_str[rd],
        gba_r_str[rb],
        gba_r_str[ro],
        src
    );
}

void gba_disassembler_thumb_load_store_sign_extented_byte_halfword(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t operation = (opcode >> 10) & 3;
    uint8_t ro = (opcode >> 6) & 7;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t src = ctx->gba->cpu.r[rb] + ctx->gba->cpu.r[ro];

    switch(operation){
        case 0x00: gba_disassembler_print("STRH"); break;
        case 0x01: gba_disassembler_print("LDSB"); break;
        case 0x02: gba_disassembler_print("LDRH"); break;
        case 0x03: gba_disassembler_print("LDSH"); break;
    }

    gba_disassembler_printf(" %s, [%s, %s] [$%08X]",gba_r_str[rd],gba_r_str[rb],gba_r_str[ro],src);
}

void gba_disassembler_thumb_load_store_with_immediate_offset(gba_disassembler_t* ctx,uint16_t opcode){
    bool byte = (opcode & (1 << 12)) != 0;
    bool load = (opcode & (1 << 11)) != 0;
    uint8_t offset = (opcode >> 6) & 31;
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t src = ctx->gba->cpu.r[rb] + (offset << (byte ? 0 : 2));

    gba_disassembler_printf(
        "%s%s %s, [%s, #$%02X] [$%08X]",
        load ? "LDR" : "STR",
        byte ? "B" : "",
        gba_r_str[rd],
        gba_r_str[rb],
        offset,
        src
    );
}

void gba_disassembler_thumb_load_store_halfword(gba_disassembler_t* ctx,uint16_t opcode){
    bool load = (opcode & (1 << 11)) != 0;
    uint8_t offset = ((opcode >> 5) & 0x3E);
    uint8_t rb = (opcode >> 3) & 7;
    uint8_t rd = opcode & 7;

    uint32_t src = ctx->gba->cpu.r[rb] + offset;

    gba_disassembler_printf(
        "%s %s, [%s, #$%02X] [$%08X]",
        load ? "LDRH" : "STRH",
        gba_r_str[rd],
        gba_r_str[rb],
        offset,
        src
    );
}

void gba_disassembler_thumb_sp_relative_load_store(gba_disassembler_t* ctx,uint16_t opcode){
    bool load = (opcode & (1 << 11)) != 0;
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;

    uint32_t src = ctx->gba->cpu.r[13] + offset;

    gba_disassembler_printf(
        "%s %s, [SP, #$%02X] [$%08X]",
        load ? "LDR" : "STR",
        gba_r_str[rd],
        offset,
        src
    );
}


void gba_disassembler_thumb_load_address(gba_disassembler_t* ctx,uint16_t opcode){
    bool sp = (opcode & (1 << 11)) != 0;
    uint8_t rd = (opcode >> 8) & 7;
    uint32_t offset = (opcode & 0xFF) << 2;

    gba_disassembler_printf("ADD %s, %s, #$%02X",gba_r_str[rd], sp ? "SP" : "PC",offset);

}

void gba_disassembler_thumb_add_offset_to_stack_pointer(gba_disassembler_t* ctx,uint16_t opcode){
    bool subtract = (opcode & (1 << 7)) != 0;
    uint32_t offset = (opcode & 0x7F) << 2;

    gba_disassembler_printf("ADD SP, %s#$%02X",subtract ? "-" : "",offset);
}


void gba_disassembler_thumb_push_pop_registers(gba_disassembler_t* ctx,uint16_t opcode){
    bool load = (opcode & (1 << 11)) != 0;
    bool r = (opcode & (1 << 8)) != 0;
    uint8_t list = opcode & 0xFF;

    gba_disassembler_printf("%s {",load ? "POP" : "PUSH");

    gba_disassembler_thumb_print_list(ctx,list);

    if(r){
        if(list != 0x00){
            gba_disassembler_print(",");
        }
        gba_disassembler_printf("%s",load ? "PC" : "LR");
    }

    gba_disassembler_print("}");
}

void gba_disassembler_thumb_multiple_load_store(gba_disassembler_t* ctx,uint16_t opcode){
    bool load = opcode & (1 << 11);
    uint8_t rb = (opcode >> 8) & 7;
    uint8_t list = opcode & 0xFF;

    gba_disassembler_printf("%s %s!, {",load ? "LDMIA" : "STMIA",gba_r_str[rb]);
    gba_disassembler_thumb_print_list(ctx,list);
    gba_disassembler_print("}");
}


void gba_disassembler_thumb_conditional_branch(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t cond = (opcode >> 8) & 15;

    uint32_t offset = opcode & 0xFF;

    if(offset & 0x00000080){
        offset |= 0xFFFFFF00;
    }

    offset <<= 1;

    uint32_t label = ctx->pc + 4 + offset;

    gba_disassembler_printf("B%s $%08X",gba_cond_str[cond],label);
}

void gba_disassembler_thumb_swi(gba_disassembler_t* ctx,uint16_t opcode){
    uint8_t comment = opcode & 0xFF;
    gba_disassembler_printf("SWI $%02X",comment);
}

void gba_disassembler_thumb_unconditional_branch(gba_disassembler_t* ctx,uint16_t opcode){
    uint32_t offset = opcode & 0x07FF;

    if(offset & 0x0400){
        offset |= 0xFFFFF800;
    }

    offset <<= 1;

    uint32_t label = ctx->pc + 4 + offset;

    gba_disassembler_printf("B $%08X",label);
}

void gba_disassembler_thumb_long_branch_with_link(gba_disassembler_t* ctx,uint16_t opcode){
    bool low_offset = (opcode & (1 << 11)) != 0;
    uint32_t offset = opcode & 0x07FF;

    uint32_t label = offset << (low_offset ? 1 : 12);

    gba_disassembler_printf("BL_%s $%02X",low_offset ? "LO" : "HI",label);
}


void gba_disassembler_thumb_undefined(gba_disassembler_t* ctx){
    gba_unused(ctx);
    gba_disassembler_print("Undefined");
}