#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

#ifdef __cplusplus
#define emu_auto auto
#else
#define emu_auto __auto_type
#endif

#define emu_printf_errno(f) fprintf(stderr,"function: %s line: %d %s: %s\n",__func__,__LINE__,#f,strerror(errno))
#define emu_printf_error(e) fprintf(stderr,"function: %s line: %d error: %s\n",__func__,__LINE__,e)

#define emu_bit(n,b) (((n) >> (b)) & 1)

#define emu_clamp(v,min,max) ((v > max) ? max : (v < min) ? min : v)

#define emu_unused(x) ((void)x)

#define emu_min(x,y)({\
    emu_auto _x_tmp = x;\
    emu_auto _y_tmp = y;\
    _x_tmp < _y_tmp ? _x_tmp : _y_tmp;\
})

#define emu_max(x,y)({\
    emu_auto _x_tmp = x;\
    emu_auto _y_tmp = y;\
    _x_tmp > _y_tmp ? _x_tmp : _y_tmp;\
})

#define emu_list_add_element(list,element,type)\
    type* current = list;\
    if(current == element) return;\
    if(current != NULL){\
        while(current->next != NULL){\
            current = current->next;\
            if(current == element) return;\
        }\
        current->next = element;\
    }\
    else{\
        list = element;\
    }\
    element->next = NULL;

#define emu_list_remove_element(list,element,type)\
    type* prev = NULL;\
    type* current = list;\
    while(current != NULL){\
        if(current == element){\
            if(prev != NULL){\
                prev->next = current->next;\
            }\
            else{\
                list = current->next;\
            }\
            break;\
        }\
        prev = current;\
        current = current->next;\
    }


typedef struct _frame_timer_t {
    uint32_t frame_count;
    uint32_t cycles;
    float fps;
#ifdef _WIN32
    LARGE_INTEGER freq;
    LARGE_INTEGER last;
#else
    struct timespec last;
#endif
} frame_timer_t;

typedef struct _ring_buffer_t {
    uint8_t *data;
    size_t size;
    size_t write;
    size_t read;
} ring_buffer_t;


#ifdef __cplusplus
extern "C" {
#endif

void frame_timer_init(frame_timer_t* ft);
void frame_timer_clock(frame_timer_t* ft);
void frame_timer_start(frame_timer_t* ft);
void frame_timer_stop(frame_timer_t* ft);

void ring_buffer_init(ring_buffer_t* rb,size_t size);
size_t ring_buffer_writeable(ring_buffer_t* rb);
size_t ring_buffer_readable(ring_buffer_t* rb);
size_t ring_buffer_write(ring_buffer_t* rb,const uint8_t* src,size_t len);
size_t ring_buffer_read(ring_buffer_t* rb,uint8_t* dst,size_t len);
void ring_buffer_clear(ring_buffer_t* rb);
void ring_buffer_free(ring_buffer_t* rb);

bool save_file(const char* filename,void* data,size_t len);
bool load_file(const char* filename,void** data,size_t* len);
bool load_save_file(const char* filename,void* dst,size_t len);

uint32_t crc32(const uint8_t* buffer,size_t len);

#ifdef __cplusplus
}
#endif