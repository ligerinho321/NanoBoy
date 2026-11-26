#include "prefetch.h"
#include "gba.h"

void gba_prefetch_init(gba_prefetch_t* prefetch,gba_t* gba){
    prefetch->gba = gba;
    prefetch->enabled = &gba->memory.waitstate_control.prefetch_enabled;
    prefetch->waitstate_table = gba->memory.waitstate_table;
}


void gba_prefetch_clock(gba_prefetch_t* prefetch,int cycles){

    //Even if prefetch is disabled via WAITCNT, it still completes the current fetch.
    if(!*prefetch->enabled && !prefetch->countdown) return;

    //When the prefetch is full, it only starts working again once it is completely empty.
    if(prefetch->full) return;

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
                    return;
                }
            }

            if(!*prefetch->enabled || !cycles) break;
        }
        else{
            prefetch->countdown -= cycles;
            break;
        }
    }
}


uint8_t gba_prefetch_read_halfword(gba_prefetch_t* prefetch){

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


void gba_prefetch_force_nonsequential(gba_t* gba,uint32_t address){
    gba_prefetch_t* prefetch  = &gba->prefetch;
    if(address == prefetch->head && !prefetch->clocked){
        prefetch->sequential = false;
    }
}


void gba_prefetch_access(gba_prefetch_t* prefetch,uint32_t address,uint8_t access,bool word){

    if(*prefetch->enabled){

        if(address != prefetch->head){

            uint8_t cycles = gba_prefetch_reset(prefetch);

            prefetch->head = address;
            prefetch->tail = address;

            cycles += gba_prefetch_read_halfword(prefetch);

            if(word) cycles += gba_prefetch_read_halfword(prefetch);

            gba_schedule_run(prefetch->gba,cycles);

            return;
        }
        else if(prefetch->length == 0){

            uint8_t cycles = gba_prefetch_read_halfword(prefetch);

            if(word) cycles += gba_prefetch_read_halfword(prefetch);

            gba_schedule_run(prefetch->gba,cycles);

            return;
        }
    }
    else{
        if(prefetch->length == 0){
            
            if(prefetch->countdown == 0){
                uint8_t page = (address >> 24) & 7;

                uint8_t cycles = prefetch->waitstate_table[page][access & gba_sequential_access];

                if(word) cycles += prefetch->waitstate_table[page][gba_sequential_access];

                gba_schedule_run(prefetch->gba,cycles);

                return;
            }
            else{
                uint8_t cycles = gba_prefetch_read_halfword(prefetch);

                if(word) cycles += prefetch->waitstate_table[(address >> 24) & 7][access & gba_sequential_access];

                gba_schedule_run(prefetch->gba,cycles);

                return;
            }
        }
    }

    prefetch->head += 2;
    --prefetch->length;

    if(word){
        if(prefetch->length > 0){

            prefetch->head += 2;
            --prefetch->length;

            gba_schedule_run(prefetch->gba,1);

            if(prefetch->full && prefetch->length == 0){
                prefetch->full = false;
                prefetch->clocked = false;
                prefetch->sequential = false;
            }
            else{
                gba_prefetch_clock(prefetch,1);
            }
        }
        else{
            if(*prefetch->enabled || prefetch->countdown){
                gba_schedule_run(prefetch->gba,gba_prefetch_read_halfword(prefetch));
            }
            else{
                gba_schedule_run(prefetch->gba,prefetch->waitstate_table[(address >> 24) & 7][access & gba_sequential_access]);
            }

            if(prefetch->full){
                prefetch->full = false;
                prefetch->clocked = false;
                prefetch->sequential = false;
            }
        }
    }
    else{
        gba_schedule_run(prefetch->gba,1);

        if(prefetch->full && prefetch->length == 0){
            prefetch->full = false;
            prefetch->clocked = false;
            prefetch->sequential = false;
        }
        else{
            gba_prefetch_clock(prefetch,1);
        }
    }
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