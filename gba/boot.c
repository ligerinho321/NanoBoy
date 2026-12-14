#include "boot.h"
#include "gba.h"

void gba_boot_init(gba_boot_t* boot,gba_t* gba){
    boot->gba = gba;
}


void gba_boot_set_path_reference(gba_t* gba,const char* path){
    gba->boot.path = path;
}

void gba_boot_remove_path_reference(gba_t* gba){
    gba->boot.path = NULL;
}


void gba_boot_enable_skip(gba_t* gba,bool enabled){
    gba->boot.skip_enabled = enabled;
}


void gba_boot_update(gba_boot_t* boot){
    boot->inserted = false;
    boot->crc32 = 0x00;

    if(!boot->path) return;

    FILE* file = fopen(boot->path,"rb");

    if(!file){
        emu_printf_errno(fopen);
        return;
    }

    fseek(file,0,SEEK_END);
    size_t size = ftell(file);
    fseek(file,0,SEEK_SET);

    if(size != gba_boot_length) goto end;

    fread(boot->data,1,gba_boot_length,file);

    boot->inserted = true;
    boot->crc32 = crc32(boot->data,gba_boot_length);

    end:
    fclose(file);
}


void gba_boot_reset(gba_boot_t* boot){
    boot->bus = 0x00;
}