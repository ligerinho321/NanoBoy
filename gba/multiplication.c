#include "multiplication.h"

typedef struct _gba_uint128_t {
    uint64_t lo;
    uint64_t hi;
} gba_uint128_t;

typedef struct _gba_csa_t {
    uint64_t output;
    uint64_t carry;
} gba_csa_t;

typedef struct _gba_booth_t {
    uint64_t output;
    bool carry;
} gba_booth_t;

typedef struct _gba_adder_output_t {
    uint32_t result;
    bool carry;
} gba_adder_output_t;


#define gba_mask_33bits 0x1FFFFFFFF

#define gba_multi_is_signed(type)\
    ((type) == gba_multi_short || (type) == gba_multi_long_signed)

#define gba_multi_is_long(type)\
    ((type) == gba_multi_long_signed || (type) == gba_multi_long_unsigned)

#define gba_should_terminate(type,multiplier)\
    ((gba_multi_is_signed(type) && (multiplier) == gba_mask_33bits) || (multiplier) == 0)



static inline uint64_t gba_sign_extend(uint64_t value,uint8_t from_size,uint8_t to_size){
    if(emu_bit(value, from_size - 1)){
        uint64_t size = to_size - from_size;
        uint64_t mask = ((1ull << size) - 1) << from_size;
        value |= mask;
    }
    return value;
}

static inline gba_uint128_t gba_uint128_ror(gba_uint128_t value,uint8_t shift){
    return (gba_uint128_t){
        .lo = (value.lo >> shift) | (value.hi << (64 - shift)),
        .hi = (value.hi >> shift) | (value.lo << (64 - shift)),
    };
}


static inline gba_booth_t gba_boot_recode(uint64_t x,uint8_t chunk){
    gba_booth_t addend = {0};

    switch(chunk){
        case 0: addend = (gba_booth_t){        0, 0}; break;
        case 1: addend = (gba_booth_t){        x, 0}; break;
        case 2: addend = (gba_booth_t){        x, 0}; break;
        case 3: addend = (gba_booth_t){   x << 1, 0}; break;
        case 4: addend = (gba_booth_t){~(x << 1), 1}; break;
        case 5: addend = (gba_booth_t){       ~x, 1}; break;
        case 6: addend = (gba_booth_t){       ~x, 1}; break;
        case 7: addend = (gba_booth_t){        0, 0}; break;
    }
    
    addend.output &= 0x3FFFFFFFF;

    return addend;
}

static inline gba_csa_t gba_perform_csa(uint64_t a,uint64_t b,uint64_t c){
    return (gba_csa_t){
        .output = a ^ b ^ c,
        .carry = (a & b) | (b & c) | (c & a)
    };
}

static inline gba_csa_t gba_perform_csa_array(gba_csa_t csa_output,uint64_t multiplicand,uint64_t multiplier,uint64_t* acc_shift_register){

    gba_csa_t final_csa_output = {0};

    for(int i = 0; i < 4; ++i){
        csa_output.output &= gba_mask_33bits;
        csa_output.carry  &= gba_mask_33bits;

        gba_booth_t addend = gba_boot_recode(multiplicand,(multiplier >> (2 * i)) & 7);

        gba_csa_t result = gba_perform_csa(csa_output.output,addend.output & gba_mask_33bits,csa_output.carry);
        result.carry <<= 1;
        result.carry |= addend.carry;

        final_csa_output.output |= (result.output & 3) << (2 * i);
        final_csa_output.carry |= (result.carry & 3) << (2 * i);

        result.output >>= 2;
        result.carry >>= 2;

        uint64_t magic = emu_bit(*acc_shift_register,0) + !emu_bit(csa_output.carry,32) + !emu_bit(addend.output,33);
        
        result.output |= magic << 31;
        result.carry |= (uint64_t)!emu_bit(*acc_shift_register,1) << 32;

        *acc_shift_register >>= 2;

        csa_output = result;
    }

    final_csa_output.output |= csa_output.output << 8;
    final_csa_output.carry |= csa_output.carry << 8;

    return final_csa_output;
}


static inline gba_adder_output_t gba_adder(uint32_t a,uint32_t b,bool carry){
    uint64_t output = (uint64_t)a + (uint64_t)b + (uint64_t)carry;
    return (gba_adder_output_t){output,output > UINT32_MAX};
}


gba_multi_output_t gba_multi_perform(uint64_t multiplicand,uint64_t multiplier,uint64_t accumulate,uint8_t type){

    bool alu_carry_in = multiplier & 1;

    if(gba_multi_is_signed(type)){
        multiplicand = gba_sign_extend(multiplicand,32,34);
        multiplier = gba_sign_extend(multiplier,32,34);
    }
    else{
        multiplicand &= gba_mask_33bits;
        multiplier &= gba_mask_33bits;
    }

    gba_csa_t csa_output = {
        .output = accumulate,
        .carry = (multiplier & 1) ? ~multiplicand : 0
    };

    uint64_t acc_shift_register = accumulate >> 34;

    gba_uint128_t partial_sum = {.lo = csa_output.output & 1,.hi = 0};
    gba_uint128_t partial_carry = {.lo = csa_output.carry & 1,.hi = 0};

    partial_sum = gba_uint128_ror(partial_sum,1);
    partial_carry = gba_uint128_ror(partial_carry,1);

    csa_output.output >>= 1;
    csa_output.carry >>= 1;

    uint8_t interations = 0;
    
    uint64_t extended_bits = emu_bit(multiplier,33) ? 0x1FE000000 : 0;

    do{
        csa_output = gba_perform_csa_array(csa_output,multiplicand,multiplier,&acc_shift_register);

        partial_sum.lo |= csa_output.output & 0xFF;
        partial_carry.lo |= csa_output.carry & 0xFF;

        csa_output.output >>= 8;
        csa_output.carry >>= 8;

        partial_sum = gba_uint128_ror(partial_sum,8);
        partial_carry = gba_uint128_ror(partial_carry,8);

        multiplier = (extended_bits | (multiplier >> 8)) & gba_mask_33bits;

        ++interations;
    }while(!gba_should_terminate(type,multiplier));

    partial_sum.lo |= csa_output.output;
    partial_carry.lo |= csa_output.carry;

    static const uint8_t ror_shift[5] = {0,23,15,7,31};

    partial_sum = gba_uint128_ror(partial_sum,ror_shift[interations]);
    partial_carry = gba_uint128_ror(partial_carry,ror_shift[interations]);

    if(gba_multi_is_long(type)){
        if(interations == 4){
            gba_adder_output_t lo = gba_adder(partial_sum.hi,partial_carry.hi,alu_carry_in);
            gba_adder_output_t hi = gba_adder(partial_sum.hi >> 32,partial_carry.hi >> 32,lo.carry);

            return (gba_multi_output_t){
                ((uint64_t)hi.result << 32) | lo.result,
                emu_bit(partial_carry.hi,63),
                interations
            };
        }
        else{
            gba_adder_output_t lo = gba_adder(partial_sum.hi >> 32,partial_carry.hi >> 32,alu_carry_in);

            uint8_t shift_amount = 2 + 8 * interations;

            partial_carry.lo = gba_sign_extend(partial_carry.lo,shift_amount,64);
            partial_sum.lo |= acc_shift_register << shift_amount;

            gba_adder_output_t hi = gba_adder(partial_sum.lo,partial_carry.lo,lo.carry);

            return (gba_multi_output_t){
                ((uint64_t)hi.result << 32) | lo.result,
                emu_bit(partial_carry.hi,63),
                interations
            };
        }
    }
    else{
        if(interations == 4){
            gba_adder_output_t lo = gba_adder(partial_sum.hi,partial_carry.hi,alu_carry_in);

            return (gba_multi_output_t){
                lo.result,
                emu_bit(partial_carry.hi,31),
                interations
            };
        }
        else{
            gba_adder_output_t lo = gba_adder(partial_sum.hi >> 32,partial_carry.hi >> 32,alu_carry_in);

            return (gba_multi_output_t){
                lo.result,
                emu_bit(partial_carry.hi,63),
                interations  
            };
        }
    }
}