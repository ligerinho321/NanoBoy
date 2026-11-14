#include "prefetch.h"
#include "gba.h"

void gba_prefetch_init(gba_prefetch_t* prefetch,gba_t* gba){
    prefetch->gba = gba;
    prefetch->enabled = &gba->memory.waitstate_control.prefetch_enabled;
    prefetch->waitstate_table = gba->memory.waitstate_table;
}


static inline void gba_prefetch_reload_countdown(gba_prefetch_t* prefetch){
    if(prefetch->countdown == 0){
        
        // The first prefetch fetch is always N-Sequential.

        prefetch->countdown = prefetch->waitstate_table[(prefetch->tail >> 24) & 7][prefetch->sequential];

        prefetch->sequential = true;
    }
}


void gba_prefetch_clock(gba_prefetch_t* prefetch,int cycles){

    //Even if prefetch is disabled via WAITCNT, it still completes the current fetch.
    if(!*prefetch->enabled && !prefetch->countdown) return;

    //When the prefetch is full, it only starts working again once it is completely empty.
    if(prefetch->full) return;

    while(true){
        gba_prefetch_reload_countdown(prefetch);

        if(cycles >= prefetch->countdown){

            cycles -= prefetch->countdown;

            prefetch->countdown = 0;

            // Prefetch does not advance if it reaches the 128Kbytes page limit.
            if((prefetch->tail & 0x1FFFF)){

                prefetch->tail += 2;

                //The Prefetch can store a maximum of 8 16bits values.
                if(++prefetch->length >= 8){
                    prefetch->full = true;
                    return;
                }
            }

            if(!*prefetch->enabled) break;
        }
        else{
            prefetch->countdown -= cycles;
            break;
        }
    }
}


void gba_prefetch_access(gba_prefetch_t* prefetch,uint32_t address,uint8_t access){

    if(address != prefetch->head){

        gba_prefetch_reset(prefetch);

        if(*prefetch->enabled){

            gba_prefetch_reload_countdown(prefetch);

            gba_clock(prefetch->gba,prefetch->countdown);

            prefetch->countdown = 0;

            prefetch->head = address + 2;
            prefetch->tail = prefetch->head;

            gba_prefetch_reload_countdown(prefetch);
        }
        else{
            gba_clock(prefetch->gba,prefetch->waitstate_table[(address >> 24) & 7][access & gba_sequential_access]);
        }

        return;
    }
    else if(*prefetch->enabled){
        if(prefetch->length == 0){

            gba_prefetch_reload_countdown(prefetch);

            gba_clock(prefetch->gba,prefetch->countdown);

            prefetch->countdown = 0;

            prefetch->tail += 2;
            prefetch->head = prefetch->tail;

            gba_prefetch_reload_countdown(prefetch);

            return;
        }
    }
    else{
        if(prefetch->length == 0){
            if(prefetch->countdown == 0){
                gba_clock(prefetch->gba,prefetch->waitstate_table[(address >> 24) & 7][access & gba_sequential_access]);
            }
            else{
                gba_clock(prefetch->gba,prefetch->countdown);

                prefetch->tail += 2;
                prefetch->head = prefetch->tail;

                prefetch->countdown = 0;

                prefetch->sequential = true;
            }
            return;
        }
    }

    prefetch->head += 2;

    --prefetch->length;
    
    // If the buffer was full and is now empty, the prefetch resumes its
    // fetch operations, starting with an N-sequential fetch.
    if(prefetch->full && prefetch->length == 0){
        prefetch->full = false;
        prefetch->sequential = false;
    }

    gba_clock(prefetch->gba,1);

    gba_prefetch_clock(prefetch,1);
}


void gba_prefetch_reset(gba_prefetch_t* prefetch){
    prefetch->head = 0;
    prefetch->tail = 0;
    prefetch->length = 0;
    prefetch->full = false;
    prefetch->sequential = false;
    prefetch->countdown = 0;
}