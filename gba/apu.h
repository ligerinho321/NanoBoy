#pragma once

#include "utils.h"
#include "../third_party/blip_buf/blip_buf.h"

enum{
    gba_audio_sample_rate = 44100,
    gba_audio_channels = 2,
    gba_audio_bytes_per_sample = sizeof(int16_t),
    gba_audio_frame_samples = gba_frame_cycles / (gba_clock_rate / gba_audio_sample_rate),
    gba_audio_mixer_buffer_samples = gba_audio_frame_samples * gba_audio_channels,

    gba_audio_ring_buffer_frames = 4,
    gba_audio_ring_buffer_size = gba_audio_mixer_buffer_samples * gba_audio_bytes_per_sample * gba_audio_ring_buffer_frames,

    gba_audio_psg_min_output = -8,
    gba_audio_psg_max_output = 7,
    
    gba_audio_pcm_min_output = -128,
    gba_audio_pcm_max_output = 127
};


typedef struct _gba_mixer_frame_t {
    blip_t* blip_left;
    blip_t* blip_right;
    int last_left_output;
    int last_right_output;
    int16_t samples[gba_audio_mixer_buffer_samples];
    int samples_count;
} gba_mixer_frame_t;

typedef struct _gba_channel_frame_t {
    blip_t* blip;
    int last_output;
    int16_t samples[gba_audio_frame_samples];
    int samples_count;
} gba_channel_frame_t;


typedef struct _gba_volume_t {
    uint8_t right;
    uint8_t left;
} gba_volume_t;

typedef struct _gba_panning_t {
    bool right;
    bool left;
} gba_panning_t;


typedef struct _gba_sweep_t {
    bool enabled;
    uint8_t shift;
    bool negate;
    uint8_t period;
    bool calc_negate;
    uint16_t shadow_frequency;
    uint8_t timer;
} gba_sweep_t;

typedef struct _gba_length_counter_t {
    bool enabled;
    uint16_t counter;
} gba_length_counter_t;

typedef struct _gba_envelope_t {
    uint8_t period;
    bool add_mode;
    uint8_t initial_volume;
    uint8_t timer;
    uint8_t current_volume;
    bool automatic_change;
} gba_envelope_t;


typedef struct _gba_square_t {
    bool has_sweep;
    bool enabled;
    bool first_clock;
    gba_panning_t panning;
    gba_sweep_t sweep;
    gba_length_counter_t length_counter;
    gba_envelope_t envelope;
    uint8_t new_duty;
    uint8_t duty;
    uint8_t duty_pos;
    gba_halfword_t frequency;
    uint32_t timer;
    int8_t output;
} gba_square_t;

typedef struct _gba_wave_t {
    bool enabled;
    gba_panning_t panning;
    bool double_banks;
    bool bank;
    bool dac_enabled;
    gba_length_counter_t length_counter;
    uint8_t volume_code;
    bool force_volume;
    gba_halfword_t frequency;
    uint32_t timer;
    uint8_t ram[32];
    uint8_t sample_buffer;
    int8_t output;
} gba_wave_t;

typedef struct _gba_noise_t {
    bool enabled;
    gba_panning_t panning;
    gba_length_counter_t length_counter;
    gba_envelope_t envelope;
    uint8_t divisor_code;
    bool width_mode;
    uint8_t clock_shift;
    uint16_t lfsr;
    uint32_t timer;
    int8_t output;
} gba_noise_t;

typedef struct _gba_pcm_t {
    gba_panning_t panning;
    uint8_t timer_index;
    uint8_t fifo[32];
    uint8_t fifo_front;
    uint8_t fifo_back;
    uint8_t fifo_count;
    int8_t output;
} gba_pcm_t;


typedef struct _gba_apu_t {
    gba_t* gba;

    bool square1_enabled;
    bool square2_enabled;
    bool wave_enabled;
    bool noise_enabled;
    bool pcm1_enabled;
    bool pcm2_enabled;

    bool enabled;

    uint8_t frame_sequencer;
    
    gba_volume_t master_volume;
    
    uint8_t psg_volume;
    
    bool pcm1_volume;
    bool pcm2_volume;
    
    uint16_t bias;

    uint8_t sampling_rate;
    uint32_t sample_period;

    gba_square_t square1;
    gba_square_t square2;
    gba_wave_t wave;
    gba_noise_t noise;
    gba_pcm_t pcm1;
    gba_pcm_t pcm2;

    uint64_t last_cycle;

    gba_mixer_frame_t mixer_frame;
    gba_channel_frame_t square1_frame;
    gba_channel_frame_t square2_frame;
    gba_channel_frame_t wave_frame;
    gba_channel_frame_t noise_frame;
    gba_channel_frame_t pcm1_frame;
    gba_channel_frame_t pcm2_frame;

    uint32_t frame_time;

    ring_buffer_t ring_buffer;

    gba_io_descriptor_t register_descriptor;

    gba_apu_handler_t* handlers;
} gba_apu_t;


#ifdef __cplusplus
extern "C" {
#endif

void gba_apu_init(gba_apu_t* apu,gba_t* gba);

void gba_apu_add_handler(gba_t* gba,gba_apu_handler_t* handler);
void gba_apu_remove_handler(gba_t* gba,gba_apu_handler_t* handler);

void gba_apu_update_rates(gba_apu_t* apu);

void gba_apu_update(gba_apu_t* apu);

void gba_apu_frame_end(gba_apu_t* apu);

void gba_apu_sample(gba_apu_t* apu);

void gba_apu_frame_sequencer_clock(gba_apu_t* apu);

void gba_length_counter_clock(gba_length_counter_t* length_counter,bool* channel_enabled);

uint16_t gba_sweep_get_new_frequency(gba_sweep_t* sweep);
void gba_sweep_clock(gba_square_t* square);

void gba_envelope_clock(gba_envelope_t* envelope);
void gba_envelope_write(gba_envelope_t* envelope,uint8_t value,bool *channel_enabled);
uint8_t gba_envelope_read(gba_envelope_t* envelope);
void gba_envelope_trigger(gba_envelope_t* envelope);


void gba_apu_write_register_byte(void* data,uint8_t value,uint16_t address);
uint8_t gba_apu_read_register_byte(void* data,uint16_t address);

void gba_apu_write_register_halfword(void* data,uint16_t value,uint16_t address);
uint16_t gba_apu_read_register_halfword(void* data,uint16_t address);

void gba_apu_write_register_word(void* data,uint32_t value,uint16_t address);
uint32_t gba_apu_read_register_word(void* data,uint16_t address);


void gba_square_clock(gba_square_t* square,uint32_t cycles);

void gba_square_write_register0(gba_square_t* square,uint8_t value);
uint8_t gba_square_read_register0(gba_square_t* square);

void gba_square_write_register1(gba_square_t* square,uint8_t value);
uint8_t gba_square_read_register1(gba_square_t* square);

void gba_square_write_register2(gba_square_t* square,uint8_t value);
uint8_t gba_square_read_register2(gba_square_t* square);

void gba_square_write_register3(gba_square_t* square,uint8_t value);

void gba_square_write_register4(gba_square_t* square,uint8_t value);
uint8_t gba_square_read_register4(gba_square_t* square);

void gba_square_update_output(gba_square_t* square);

void gba_square_reset(gba_square_t* square);



void gba_wave_clock(gba_wave_t* wave,uint32_t cycles);

void gba_wave_write_register0(gba_wave_t* wave,uint8_t value);
uint8_t gba_wave_read_register0(gba_wave_t* wave);

void gba_wave_write_register1(gba_wave_t* wave,uint8_t value);

void gba_wave_write_register2(gba_wave_t* wave,uint8_t value);
uint8_t gba_wave_read_register2(gba_wave_t* wave);

void gba_wave_write_register3(gba_wave_t* wave,uint8_t value);

void gba_wave_write_register4(gba_wave_t* wave,uint8_t value);
uint8_t gba_wave_read_register4(gba_wave_t* wave);

void gba_wave_write_ram_byte(gba_wave_t* wave,uint8_t value,uint16_t address);
uint8_t gba_wave_read_ram_byte(gba_wave_t* wave,uint16_t address);

void gba_wave_write_ram_halfword(gba_wave_t* wave,uint16_t value,uint16_t address);
uint16_t gba_wave_read_ram_halfword(gba_wave_t* wave,uint16_t address);

void gba_wave_write_ram_word(gba_wave_t* wave,uint32_t value,uint16_t address);
uint32_t gba_wave_read_ram_word(gba_wave_t* wave,uint16_t address);

void gba_wave_update_output(gba_wave_t* wave);

void gba_wave_reset(gba_wave_t* wave,bool hardware);



void gba_noise_clock(gba_noise_t* noise,uint32_t cycles);

void gba_noise_write_register1(gba_noise_t* noise,uint8_t value);

void gba_noise_write_register2(gba_noise_t* noise,uint8_t value);
uint8_t gba_noise_read_register2(gba_noise_t* noise);

void gba_noise_write_register3(gba_noise_t* noise,uint8_t value);
uint8_t gba_noise_read_register3(gba_noise_t* noise);

void gba_noise_write_register4(gba_noise_t* noise,uint8_t value);
uint8_t gba_noise_read_register4(gba_noise_t* noise);

void gba_noise_update_output(gba_noise_t* noise);

void gba_noise_reset(gba_noise_t* noise);


void gba_pcm_clock(gba_apu_t* apu,uint8_t index);
void gba_pcm_fifo_push(gba_pcm_t* pcm,uint8_t value);
void gba_pcm_fifo_pop(gba_pcm_t* pcm);
void gba_pcm_fifo_reset(gba_pcm_t* pcm);
void gba_pcm_reset(gba_pcm_t* pcm);


void gba_apu_reset(gba_apu_t* apu,bool hardware);


void gba_apu_free(gba_apu_t* apu);


void gba_mixer_frame_end(gba_mixer_frame_t* mf);
void gba_mixer_frame_add_delta(gba_mixer_frame_t* mf,int clock_time,int left_output,int right_output);
void gba_mixer_frame_reset(gba_mixer_frame_t* mf);

void gba_channel_frame_end(gba_channel_frame_t* cf);
void gba_channel_frame_add_delta(gba_channel_frame_t* cf,int clock_time,int output);
void gba_channel_frame_reset(gba_channel_frame_t* cf);

#ifdef __cplusplus
}
#endif