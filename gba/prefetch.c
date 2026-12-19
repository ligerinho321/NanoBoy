#include "prefetch.h"
#include "gba.h"

void gba_prefetch_init(gba_prefetch_t* prefetch,gba_t* gba){
    prefetch->gba = gba;
}


void gba_prefetch_clock(gba_prefetch_t* prefetch,int cycles){

    // Even if prefetch is disabled via WAITCNT, it still completes the current fetch.

    // Does prefetch not work when the code is executing outside of ROM?

    // When the prefetch is full, it only starts working again once it is completely empty.

    prefetch->clocked = true;

    while(true){
        if(prefetch->countdown == 0){
            prefetch->countdown = prefetch->waitstate_table[(prefetch->tail >> 24) & 7][prefetch->sequential];
            prefetch->sequential = true;
        }

        if(cycles >= prefetch->countdown){

            cycles -= prefetch->countdown;

            prefetch->countdown = 0;

            // Prefetch does not advance if it reaches the 128Kbytes page limit.
            if((prefetch->tail & 0x1FFFF)){

                prefetch->tail += 2;

                //The Prefetch can store a maximum of 8 16bits values.
                if(++prefetch->length >= 8){
                    prefetch->full = true;
                    break;
                }
            }

            if(!prefetch->enabled || !cycles) break;
        }
        else{
            prefetch->countdown -= cycles;
            break;
        }
    }
}


void gba_prefetch_force_nonsequential(gba_t* gba,uint32_t address){
    gba_prefetch_t* prefetch  = &gba->prefetch;
    if(address == prefetch->head && !prefetch->clocked){
        prefetch->sequential = false;
    }
}


static inline uint8_t gba_prefetch_read_halfword(gba_prefetch_t* prefetch){

    if(prefetch->countdown == 0){
        prefetch->countdown = prefetch->waitstate_table[(prefetch->tail >> 24) & 7][prefetch->sequential];
    }

    uint8_t countdown = prefetch->countdown;

    prefetch->head += 2;
    prefetch->tail += 2;
    prefetch->countdown = 0;
    prefetch->sequential = true;

    return countdown;
}


static inline __attribute__((always_inline))
void gba_prefetch_access(gba_prefetch_t* prefetch,uint32_t address,bool sequential,bool word){

    uint8_t cycles = 0;

    if(!(address & 0x1FFFF)){
        sequential = false;

        if(prefetch->head > 0){
            cycles += gba_prefetch_reset(prefetch);
        }
    }
    else if(prefetch->full && prefetch->length == 0){
        prefetch->full = false;
        prefetch->clocked = false;
        prefetch->sequential = false;
    }

    if(prefetch->enabled){
        if(address != prefetch->head){

            if(prefetch->head > 0){
                cycles += gba_prefetch_reset(prefetch);
            }

            prefetch->head = address;
            prefetch->tail = address;

            cycles += gba_prefetch_read_halfword(prefetch);

            if(word) cycles += gba_prefetch_read_halfword(prefetch);

            goto end;
        }
        else if(prefetch->length == 0){

            cycles += gba_prefetch_read_halfword(prefetch);

            if(word) cycles += gba_prefetch_read_halfword(prefetch);

            goto end;
        }
    }
    else if(prefetch->length == 0){
            
        if(prefetch->countdown == 0){
            uint8_t page = (address >> 24) & 7;

            cycles += prefetch->waitstate_table[page][sequential];

            if(word) cycles += prefetch->waitstate_table[page][1];
        }
        else{
            cycles += gba_prefetch_read_halfword(prefetch);

            if(word) cycles += prefetch->waitstate_table[(address >> 24) & 7][sequential];
        }

        goto end;
    }

    prefetch->head += 2;
    --prefetch->length;

    if(word){
        if(prefetch->length > 0){

            prefetch->head += 2;
            --prefetch->length;

            cycles += 1;
            
            if(gba_prefetch_need_clock(prefetch)){
                gba_prefetch_clock(prefetch,1);
            }
        }
        else{
            if(prefetch->enabled || prefetch->countdown){
                cycles += gba_prefetch_read_halfword(prefetch);
            }
            else{
                cycles += prefetch->waitstate_table[(address >> 24) & 7][sequential];
            }
        }
    }
    else{
        cycles += 1;

        if(gba_prefetch_need_clock(prefetch)){
            gba_prefetch_clock(prefetch,1);
        }
    }

    end:
    gba_add_cycles(prefetch->gba,cycles);
}


void gba_prefetch_halfword_access(gba_prefetch_t* prefetch,uint32_t address,bool sequential){
    gba_prefetch_access(prefetch,address & ~0x01,sequential,false);
}

void gba_prefetch_word_access(gba_prefetch_t* prefetch,uint32_t address,bool sequential){
    gba_prefetch_access(prefetch,address & ~0x03,sequential,true);
}


bool gba_prefetch_reset(gba_prefetch_t* prefetch){
    
    bool penalty = prefetch->countdown == 1;
    
    prefetch->head = 0;
    prefetch->tail = 0;
    prefetch->length = 0;
    prefetch->full = false;
    prefetch->clocked = false;
    prefetch->sequential = false;
    prefetch->countdown = 0;

    return penalty;
}