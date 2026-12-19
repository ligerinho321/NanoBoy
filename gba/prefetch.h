#pragma once

#include "utils.h"

typedef struct _gba_prefetch_t {
    gba_t* gba;

    bool enabled;
    uint8_t waitstate_table[8][2];

    uint32_t head;
    uint32_t tail;

    uint8_t length;

    bool full;
    bool clocked;
    bool sequential;
    uint8_t countdown;
} gba_prefetch_t;
    
#define gba_prefetch_need_clock(prefetch)\
    (((prefetch)->enabled || (prefetch)->countdown) && (prefetch)->head && !(prefetch)->full)

#ifdef __cplusplus
extern "C" {
#endif

void gba_prefetch_init(gba_prefetch_t* prefetch,gba_t* gba);

void gba_prefetch_clock(gba_prefetch_t* prefetch,int cycles);

void gba_prefetch_force_nonsequential(gba_t* gba,uint32_t address);

void gba_prefetch_halfword_access(gba_prefetch_t* prefetch,uint32_t address,bool sequential);
void gba_prefetch_word_access(gba_prefetch_t* prefetch,uint32_t address,bool sequential);

bool gba_prefetch_reset(gba_prefetch_t* prefetch);

#ifdef __cplusplus
}
#endif