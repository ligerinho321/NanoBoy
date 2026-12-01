#pragma once

#include "utils.h"

enum {
    gba_multi_short,
    gba_multi_long_signed,
    gba_multi_long_unsigned
};

typedef struct _gba_multi_output_t {
    uint64_t result;
    bool carry;
    uint8_t cycles;
} gba_multi_output_t;


#define gba_mul(rm,rs)\
    gba_multi_perform(rm,rs,0,gba_multi_short)

#define gba_mula(rm,rs,rn)\
    gba_multi_perform(rm,rs,rn,gba_multi_short)


#define gba_umull(rm,rs)\
    gba_multi_perform(rm,rs,0,gba_multi_long_unsigned)

#define gba_umlal(rm,rs,rdlo,rdhi)\
    gba_multi_perform(rm,rs,((uint64_t)rdhi << 32) | rdlo,gba_multi_long_unsigned)

    
#define gba_smull(rm,rs)\
    gba_multi_perform(rm,rs,0,gba_multi_long_signed)

#define gba_smlal(rm,rs,rdlo,rdhi)\
    gba_multi_perform(rm,rs,((uint64_t)rdhi << 32) | rdlo,gba_multi_long_signed)
    

#ifdef __cplusplus
extern "C" {
#endif

gba_multi_output_t gba_multi_perform(uint64_t multiplicand,uint64_t multiplier,uint64_t accumulate,uint8_t type);

#ifdef __cplusplus
}
#endif