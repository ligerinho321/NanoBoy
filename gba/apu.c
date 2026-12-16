#include "apu.h"
#include "gba.h"

#define gba_apu_frame_sequencer_period 32768

const bool gba_square_duty_table[4][8] = {
    {0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1},
    {0,1,1,1,1,1,1,0}
};

const uint8_t gba_wave_volume_shift[4] = {
    4,0,1,2
};

const uint16_t gba_noise_divisor[8] = {
    32,64,128,192,256,320,384,448
};


void gba_apu_init(gba_apu_t* apu,gba_t* gba){
    apu->gba = gba;

    apu->square1_enabled = true;
    apu->square2_enabled = true;
    apu->wave_enabled = true;
    apu->noise_enabled = true;
    apu->pcm1_enabled = true;
    apu->pcm2_enabled = true;

    apu->square1.has_sweep = true;
    apu->square2.has_sweep = false;

    apu->mixer_frame.blip_left = blip_new(gba_audio_frame_samples);
    apu->mixer_frame.blip_right = blip_new(gba_audio_frame_samples);

    apu->square1_frame.blip = blip_new(gba_audio_frame_samples);
    apu->square2_frame.blip = blip_new(gba_audio_frame_samples);
    apu->wave_frame.blip = blip_new(gba_audio_frame_samples);
    apu->noise_frame.blip = blip_new(gba_audio_frame_samples);
    apu->pcm1_frame.blip = blip_new(gba_audio_frame_samples);
    apu->pcm2_frame.blip = blip_new(gba_audio_frame_samples);

    apu->register_descriptor = (gba_io_descriptor_t){
        .write_byte = gba_apu_write_register_byte,
        .read_byte = gba_apu_read_register_byte,

        .write_halfword = gba_apu_write_register_halfword,
        .read_halfword = gba_apu_read_register_halfword,

        .write_word = gba_apu_write_register_word,
        .read_word = gba_apu_read_register_word,

        .data = apu
    };

    ring_buffer_init(&apu->ring_buffer,gba_audio_ring_buffer_size);

    gba_apu_update_rates(apu);
}


void gba_apu_add_handler(gba_t* gba,gba_apu_handler_t* handler){
    emu_list_add_element(gba->apu.handlers,handler,gba_apu_handler_t);
}

void gba_apu_remove_handler(gba_t* gba,gba_apu_handler_t* handler){
    gba_apu_t* apu = &gba->apu;

    emu_list_remove_element(apu->handlers,handler,gba_apu_handler_t);

    if(!apu->handlers){
        gba_channel_frame_reset(&apu->square1_frame);
        gba_channel_frame_reset(&apu->square2_frame);
        gba_channel_frame_reset(&apu->wave_frame);
        gba_channel_frame_reset(&apu->noise_frame);
        gba_channel_frame_reset(&apu->pcm1_frame);
        gba_channel_frame_reset(&apu->pcm2_frame);
    }
}


void gba_apu_update_rates(gba_apu_t* apu){
    int clock_rate = gba_clock_rate * apu->gba->speed;

    blip_set_rates(apu->mixer_frame.blip_left,clock_rate,gba_audio_sample_rate);
    blip_set_rates(apu->mixer_frame.blip_right,clock_rate,gba_audio_sample_rate);

    blip_set_rates(apu->square1_frame.blip,clock_rate,gba_audio_sample_rate);
    blip_set_rates(apu->square2_frame.blip,clock_rate,gba_audio_sample_rate);
    blip_set_rates(apu->wave_frame.blip,clock_rate,gba_audio_sample_rate);
    blip_set_rates(apu->noise_frame.blip,clock_rate,gba_audio_sample_rate);
    blip_set_rates(apu->pcm1_frame.blip,clock_rate,gba_audio_sample_rate);
    blip_set_rates(apu->pcm2_frame.blip,clock_rate,gba_audio_sample_rate);
}


void gba_apu_update(gba_apu_t* apu){
    uint64_t cycles_to_run = apu->gba->cycle - apu->last_cycle;
    apu->last_cycle = apu->gba->cycle;

    if(!apu->enabled) return;

    gba_square_t* square1 = &apu->square1;
    gba_square_t* square2 = &apu->square2;
    gba_wave_t* wave = &apu->wave;
    gba_noise_t* noise = &apu->noise;
    
    while(cycles_to_run > 0){
        uint64_t cycles = cycles_to_run;

        if(square1->enabled && square1->timer < cycles) cycles = square1->timer;
        if(square2->enabled && square2->timer < cycles) cycles = square2->timer;
        if(wave->enabled && wave->timer < cycles)       cycles = wave->timer;
        if(noise->enabled && noise->timer < cycles)     cycles = noise->timer;

        if(square1->enabled) gba_square_clock(square1,cycles);
        if(square2->enabled) gba_square_clock(square2,cycles);
        if(wave->enabled)    gba_wave_clock(wave,cycles);
        if(noise->enabled)   gba_noise_clock(noise,cycles);
        
        cycles_to_run -= cycles;
    }
}


void gba_apu_frame_end(gba_apu_t* apu){

    gba_mixer_frame_end(&apu->mixer_frame);

    if(apu->handlers != NULL){
        gba_channel_frame_end(&apu->square1_frame);
        gba_channel_frame_end(&apu->square2_frame);
        gba_channel_frame_end(&apu->wave_frame);
        gba_channel_frame_end(&apu->noise_frame);
        gba_channel_frame_end(&apu->pcm1_frame);
        gba_channel_frame_end(&apu->pcm2_frame);

        gba_apu_handler_t* handler = apu->handlers;
        do{
            handler->callback(handler->userdata);
            handler = handler->next;
        }while(handler != NULL);
    }

    size_t len = apu->mixer_frame.samples_count * gba_audio_bytes_per_sample;

#ifdef _WIN32
    while(ring_buffer_writeable(&apu->ring_buffer) < len){
        Sleep(1);
    }
#else
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 1000000;
    while(ring_buffer_writeable(&apu->ring_buffer) < len){
        nanosleep(&ts,NULL);
    }
#endif

    ring_buffer_write(&apu->ring_buffer,(uint8_t*)apu->mixer_frame.samples,len);
}


void gba_apu_sample(gba_t* gba){
    gba_apu_t* apu = &gba->apu;
    
    gba_apu_update(apu);

    apu->frame_time += apu->sample_period;

    if(apu->frame_time >= gba_frame_cycles){
        apu->frame_time -= gba_frame_cycles;
        gba_apu_frame_end(apu);
    }

    apu->sample_period = 0x200 >> apu->sampling_rate;

    int8_t square1_output = apu->square1_enabled ? apu->square1.output : 0;
    int8_t square2_output = apu->square2_enabled ? apu->square2.output : 0;
    int8_t wave_output = apu->wave_enabled ? apu->wave.output : 0;
    int8_t noise_output = apu->noise_enabled ? apu->noise.output : 0;
    int8_t pcm1_output = apu->pcm1_enabled ? apu->pcm1.output : 0;
    int8_t pcm2_output = apu->pcm2_enabled ? apu->pcm2.output : 0;

    uint8_t psg_shift_volume = apu->psg_volume >= 3 ? 0 : 2 - apu->psg_volume;

    int psg_left_output = (
        (square1_output * apu->square1.panning.left) +
        (square2_output * apu->square2.panning.left) +
        (wave_output * apu->wave.panning.left) +
        (noise_output * apu->noise.panning.left)
    );

    psg_left_output = (psg_left_output * (apu->master_volume.left + 1)) >> psg_shift_volume;


    int psg_right_output = (
        (square1_output * apu->square1.panning.right) +
        (square2_output * apu->square2.panning.right) +
        (wave_output * apu->wave.panning.right) +
        (noise_output * apu->noise.panning.right)
    );

    psg_right_output = (psg_right_output * (apu->master_volume.right + 1)) >> psg_shift_volume;


    int left_output = (
        apu->bias +
        psg_left_output +
        ((pcm1_output * apu->pcm1.panning.left) << apu->pcm1_volume) +
        ((pcm2_output * apu->pcm2.panning.left) << apu->pcm2_volume)
    );

    left_output = (emu_clamp(left_output,0x000,0x3FF) - apu->bias) << 0x06;

    int right_output = (
        apu->bias +
        psg_right_output +
        ((pcm1_output * apu->pcm1.panning.right) << apu->pcm1_volume) +
        ((pcm2_output * apu->pcm2.panning.right) << apu->pcm2_volume)
    );

    right_output = (emu_clamp(right_output,0x000,0x3FF) - apu->bias) << 0x06;

    gba_mixer_frame_add_delta(&apu->mixer_frame,apu->frame_time,left_output,right_output);

    if(apu->handlers != NULL){
        gba_channel_frame_add_delta(&apu->square1_frame,apu->frame_time,square1_output);
        gba_channel_frame_add_delta(&apu->square2_frame,apu->frame_time,square2_output);
        gba_channel_frame_add_delta(&apu->wave_frame,apu->frame_time,wave_output);
        gba_channel_frame_add_delta(&apu->noise_frame,apu->frame_time,noise_output);
        gba_channel_frame_add_delta(&apu->pcm1_frame,apu->frame_time,pcm1_output);
        gba_channel_frame_add_delta(&apu->pcm2_frame,apu->frame_time,pcm2_output);
    }

    gba_schedule_add(gba,gba_event_apu_sample,gba->cycle + apu->sample_period);
}

void gba_apu_frame_sequencer(gba_t* gba){
    gba_apu_t* apu = &gba->apu;

    if(apu->enabled){
        gba_apu_update(apu);

        if(!(apu->frame_sequencer & 1)){
            gba_length_counter_clock(&apu->square1.length_counter,&apu->square1.enabled);
            gba_length_counter_clock(&apu->square2.length_counter,&apu->square2.enabled);
            gba_length_counter_clock(&apu->wave.length_counter,&apu->wave.enabled);
            gba_length_counter_clock(&apu->noise.length_counter,&apu->noise.enabled);
        }

        if(apu->frame_sequencer == 7){
            gba_envelope_clock(&apu->square1.envelope);
            gba_envelope_clock(&apu->square2.envelope);
            gba_envelope_clock(&apu->noise.envelope);
        }

        if((apu->frame_sequencer & 3) == 2){
            gba_sweep_clock(&apu->square1);
        }

        gba_square_update_output(&apu->square1);
        gba_square_update_output(&apu->square2);
        gba_wave_update_output(&apu->wave);
        gba_noise_update_output(&apu->noise);

        apu->frame_sequencer = (apu->frame_sequencer + 1) & 7;
    }

    gba_schedule_add(gba,gba_event_apu_frame_sequencer,gba->cycle + gba_apu_frame_sequencer_period);
}


void gba_length_counter_clock(gba_length_counter_t* length_counter,bool* channel_enabled){
    if(!length_counter->enabled) return;

    if(length_counter->counter && --length_counter->counter == 0){
        *channel_enabled = false;
    }
}


uint16_t gba_sweep_get_new_frequency(gba_sweep_t* sweep){
    uint16_t delta = sweep->shadow_frequency >> sweep->shift;
    return sweep->negate ? sweep->shadow_frequency - delta : sweep->shadow_frequency + delta;
}

void gba_sweep_clock(gba_square_t* square){
    gba_sweep_t* sweep = &square->sweep;

    if(!sweep->enabled || --sweep->timer > 0x00) return;

    if(sweep->period){
        sweep->timer = sweep->period;
    }
    else{
        sweep->timer = 0x08;
        return;
    }

    uint16_t new_frequency = gba_sweep_get_new_frequency(sweep);

    sweep->calc_negate = sweep->negate;

    if(new_frequency > 0x7FF){
        square->enabled = false;
        return;
    }

    if(sweep->shift > 0x00){
        sweep->shadow_frequency = new_frequency;
        square->frequency = new_frequency;

        new_frequency = gba_sweep_get_new_frequency(sweep);

        if(new_frequency > 0x7FF){
            square->enabled = false;
        }
    }
}


void gba_envelope_clock(gba_envelope_t* envelope){
    if(!envelope->period) return;

    if(envelope->timer && --envelope->timer > 0x00) return;

    envelope->timer = envelope->period;

    if(!envelope->automatic_change) return;

    if(envelope->add_mode){
        if(envelope->current_volume < 0x0F){
            ++envelope->current_volume;
        }
        else{
            envelope->automatic_change = false;
        }
    }
    else{
        if(envelope->current_volume > 0x00){
            --envelope->current_volume;
        }
        else{
            envelope->automatic_change = false;
        }
    }
}


static inline void gba_apu_write_psg_master_volume(gba_apu_t* apu,uint8_t value){
    apu->master_volume.right = value & 0x07;
    apu->master_volume.left = (value >> 0x04) & 0x07;
}

static inline uint8_t gba_apu_read_psg_master_volume(gba_apu_t* apu){
    return ((apu->master_volume.left & 0x07) << 0x04) | (apu->master_volume.right & 0x07);
}


static inline void gba_apu_write_psg_panning(gba_apu_t* apu,uint8_t value){
    apu->square1.panning.right = (value & 0x01) != 0x00;
    apu->square1.panning.left = (value & 0x10) != 0x00;

    apu->square2.panning.right = (value & 0x02) != 0x00;
    apu->square2.panning.left = (value & 0x20) != 0x00;

    apu->wave.panning.right = (value & 0x04) != 0x00;
    apu->wave.panning.left = (value & 0x40) != 0x00;

    apu->noise.panning.right = (value & 0x08) != 0x00;
    apu->noise.panning.left = (value & 0x80) != 0x00;
}

static inline uint8_t gba_apu_read_psg_panning(gba_apu_t* apu){
    return (
        (apu->square1.panning.right ? 0x01 : 0x00) |
        (apu->square2.panning.right ? 0x02 : 0x00) |
        (apu->wave.panning.right ? 0x04 : 0x00) |
        (apu->noise.panning.right ? 0x08 : 0x00) |
        (apu->square1.panning.left ? 0x10 : 0x00) |
        (apu->square2.panning.left ? 0x20 : 0x00) |
        (apu->wave.panning.left ? 0x40 : 0x00) |
        (apu->noise.panning.left ? 0x80 : 0x00)
    );
}


static inline void gba_apu_write_control_mixing(gba_apu_t* apu,uint8_t value){
    apu->psg_volume = value & 0x03;
    apu->pcm1_volume = (value & 0x04) != 0x00;
    apu->pcm2_volume = (value & 0x08) != 0x00;
}

static inline uint8_t gba_apu_read_control_mixing(gba_apu_t* apu){
    return (
        (apu->psg_volume & 0x03) |
        (apu->pcm1_volume ? 0x04 : 0x00) |
        (apu->pcm2_volume ? 0x08 : 0x00)
    );
}


static inline void gba_apu_write_pcm_control(gba_apu_t* apu,uint8_t value){
    apu->pcm1.panning.right = (value & 0x01) != 0x00;
    apu->pcm1.panning.left = (value & 0x02) != 0x00;
    apu->pcm1.timer_index = (value & 0x04) != 0x00;

    if(value & 0x08){
        gba_pcm_fifo_reset(&apu->pcm1);
    }

    apu->pcm2.panning.right = (value & 0x10) != 0x00;
    apu->pcm2.panning.left = (value & 0x20) != 0x00;
    apu->pcm2.timer_index = (value & 0x40) != 0x00;
    
    if(value & 0x80){
        gba_pcm_fifo_reset(&apu->pcm2);
    }
}

static inline uint8_t gba_apu_read_pcm_control(gba_apu_t* apu){
    return (
        (apu->pcm1.panning.right ? 0x01 : 0x00) |
        (apu->pcm1.panning.left ? 0x02 : 0x00) |
        (apu->pcm1.timer_index ? 0x04 : 0x00) |
        (apu->pcm2.panning.right ? 0x10 : 0x00) |
        (apu->pcm2.panning.left ? 0x20 : 0x00) |
        (apu->pcm2.timer_index ? 0x40 : 0x00)
    );
}


static inline void gba_apu_write_control(gba_apu_t* apu,uint8_t value){
    bool new_enabled = (value & 0x80) != 0x00;

    if(!apu->enabled && new_enabled){
        apu->enabled = true;
    }
    else if(apu->enabled && !new_enabled){
        gba_apu_reset(apu,false);
    }
}

static inline uint8_t gba_apu_read_control(gba_apu_t* apu){
    return (
        (apu->square1.enabled ? 0x01 : 0x00) |
        (apu->square2.enabled ? 0x02 : 0x00) |
        (apu->wave.enabled ? 0x04 : 0x00) |
        (apu->noise.enabled ? 0x08 : 0x00) |
        (apu->enabled ? 0x80 : 0x00)
    );
}



void gba_apu_write_register_byte(void* data,uint8_t value,uint16_t address){

    gba_apu_t* apu = (gba_apu_t*)data;

    if(!apu->enabled && address < 0x0082) return;

    gba_apu_update(apu);

    switch(address){
        // NR10
        case 0x0060: gba_square_write_register0(&apu->square1,value); break;
        case 0x0061: break;
        // NR11
        case 0x0062: gba_square_write_register1(&apu->square1,value); break;
        // NR12
        case 0x0063: gba_square_write_register2(&apu->square1,value); break;

        // NR13
        case 0x0064: gba_square_write_register3(&apu->square1,value); break;
        // NR14:
        case 0x0065: gba_square_write_register4(&apu->square1,value); break;
        case 0x0066: break;
        case 0x0067: break;

        // NR21
        case 0x0068: gba_square_write_register1(&apu->square2,value); break;
        // NR22
        case 0x0069: gba_square_write_register2(&apu->square2,value); break;
        case 0x006A: break;
        case 0x006B: break;

        // NR23
        case 0x006C: gba_square_write_register3(&apu->square2,value); break;
        // NR24:
        case 0x006D: gba_square_write_register4(&apu->square2,value); break;
        case 0x006E: break;
        case 0x006F: break;

        // NR30
        case 0x0070: gba_wave_write_register0(&apu->wave,value); break;
        case 0x0071: break;
        // NR31
        case 0x0072: gba_wave_write_register1(&apu->wave,value); break;
        // NR32
        case 0x0073: gba_wave_write_register2(&apu->wave,value); break;

        // NR33
        case 0x0074: gba_wave_write_register3(&apu->wave,value); break;
        // NR34
        case 0x0075: gba_wave_write_register4(&apu->wave,value); break;
        case 0x0076: break;
        case 0x0077: break;

        // NR41
        case 0x0078: gba_noise_write_register1(&apu->noise,value); break;
        // NR42
        case 0x0079: gba_noise_write_register2(&apu->noise,value); break;
        case 0x007A: break;
        case 0x007B: break;

        // NR43
        case 0x007C: gba_noise_write_register3(&apu->noise,value); break;
        // NR44
        case 0x007D: gba_noise_write_register4(&apu->noise,value); break;
        case 0x007E: break;
        case 0x007F: break;

        // NR50
        case 0x0080: gba_apu_write_psg_master_volume(apu,value); break;
        // NR51
        case 0x0081: gba_apu_write_psg_panning(apu,value); break;
        // Control Mixing
        case 0x0082: gba_apu_write_control_mixing(apu,value); break;
        // PCM Control
        case 0x0083: gba_apu_write_pcm_control(apu,value); break;

        // NR52
        case 0x0084: gba_apu_write_control(apu,value); break;
        case 0x0085: break;
        case 0x0086: break;
        case 0x0087: break;

        // PWM Control
        case 0x0088:{
            apu->bias = (apu->bias & 0x300) | (value & 0xFE);
            break;
        }
        case 0x0089:{
            apu->bias = ((value & 0x03) << 0x08) | (apu->bias & 0xFE);
            apu->sampling_rate = (value >> 0x06) & 0x03;
            break;
        }
        case 0x008A: break;
        case 0x008B: break;

        //Wave RAM
        case 0x0090: case 0x0091: case 0x0092: case 0x0093:
        case 0x0094: case 0x0095: case 0x0096: case 0x0097:
        case 0x0098: case 0x0099: case 0x009A: case 0x009B:
        case 0x009C: case 0x009D: case 0x009E: case 0x009F:
            gba_wave_write_ram_byte(&apu->wave,value,address);
            break;

        // PCM1 FIFO
        case 0x00A0: case 0x00A1: case 0x00A2: case 0x00A3:
            if(apu->enabled){
                gba_pcm_fifo_push(&apu->pcm1,value);
            }
            break;

        // PCM2 FIFO
        case 0x00A4: case 0x00A5: case 0x00A6: case 0x00A7:
            if(apu->enabled){
                gba_pcm_fifo_push(&apu->pcm2,value);
            }
            break;
    }
}

uint8_t gba_apu_read_register_byte(void* data,uint16_t address){

    gba_apu_t* apu = (gba_apu_t*)data;

    gba_apu_update(apu);

    uint8_t value = gba_memory_bus_byte(&apu->gba->memory,address);

    switch(address){
        // NR10
        case 0x0060: value = gba_square_read_register0(&apu->square1); break;
        case 0x0061: value = 0x00; break;
        // NR11
        case 0x0062: value = gba_square_read_register1(&apu->square1); break;
        // NR12
        case 0x0063: value = gba_square_read_register2(&apu->square1); break;

        // NR13
        case 0x0064: value = 0x00; break;
        // NR14:
        case 0x0065: value = gba_square_read_register4(&apu->square1); break;
        case 0x0066: value = 0x00; break;
        case 0x0067: value = 0x00; break;

        // NR21
        case 0x0068: value = gba_square_read_register1(&apu->square2); break;
        // NR22
        case 0x0069: value = gba_square_read_register2(&apu->square2); break;
        case 0x006A: value = 0x00; break;
        case 0x006B: value = 0x00; break;

        // NR23
        case 0x006C: value = 0x00; break;
        // NR24:
        case 0x006D: value = gba_square_read_register4(&apu->square2); break;
        case 0x006E: value = 0x00; break;
        case 0x006F: value = 0x00; break;

        // NR30
        case 0x0070: value = gba_wave_read_register0(&apu->wave); break;
        case 0x0071: value = 0x00; break;
        // NR31
        case 0x0072: value = 0x00; break;
        // NR32
        case 0x0073: value = gba_wave_read_register2(&apu->wave); break;

        // NR33
        case 0x0074: value = 0x00; break;
        // NR34
        case 0x0075: value = gba_wave_read_register4(&apu->wave); break;
        case 0x0076: value = 0x00; break;
        case 0x0077: value = 0x00; break;

        // NR41
        case 0x0078: value = 0x00; break;
        // NR42
        case 0x0079: value = gba_noise_read_register2(&apu->noise); break;
        case 0x007A: value = 0x00; break;
        case 0x007B: value = 0x00; break;

        // NR43
        case 0x007C: value = gba_noise_read_register3(&apu->noise); break;
        // NR44
        case 0x007D: value = gba_noise_read_register4(&apu->noise); break;
        case 0x007E: value = 0x00; break;
        case 0x007F: value = 0x00; break;

        // NR50
        case 0x0080: value = gba_apu_read_psg_master_volume(apu); break;
        // NR51
        case 0x0081: value = gba_apu_read_psg_panning(apu); break;
        // Control Mixing
        case 0x0082: value = gba_apu_read_control_mixing(apu); break;
        // PCM Control
        case 0x0083: value = gba_apu_read_pcm_control(apu); break;

        // NR52
        case 0x0084: value = gba_apu_read_control(apu); break;
        case 0x0085: value = 0x00; break;
        case 0x0086: value = 0x00; break;
        case 0x0087: value = 0x00; break;


        // PWM Control
        case 0x0088:{
            value = apu->bias & 0xFE;
            break;
        }
        case 0x0089:{
            value = (
                ((apu->bias >> 0x08) & 0x03) |
                ((apu->sampling_rate & 0x03) << 0x06)
            );
            break;
        }
        case 0x008A: value = 0x00; break;
        case 0x008B: value = 0x00; break;

        //Wave RAM
        case 0x0090: case 0x0091: case 0x0092: case 0x0093:
        case 0x0094: case 0x0095: case 0x0096: case 0x0097:
        case 0x0098: case 0x0099: case 0x009A: case 0x009B:
        case 0x009C: case 0x009D: case 0x009E: case 0x009F:
            value = gba_wave_read_ram_byte(&apu->wave,address);
            break;
    }

    return value;
}


void gba_apu_write_register_halfword(void* data,uint16_t value,uint16_t address){
    gba_apu_t* apu = (gba_apu_t*)data;

    if(!apu->enabled && address < 0x0082) return;

    gba_apu_update(apu);

    switch(address){
        // NR10
        case 0x0060:
            gba_square_write_register0(&apu->square1,(value >> 0x00) & 0xFF);
            break;
        // NR11 / NR12
        case 0x0062:
            gba_square_write_register1(&apu->square1,(value >> 0x00) & 0xFF);
            gba_square_write_register2(&apu->square1,(value >> 0x08) & 0xFF);
            break;

        // NR13 / NR14
        case 0x0064:
            gba_square_write_register3(&apu->square1,(value >> 0x00) & 0xFF);
            gba_square_write_register4(&apu->square1,(value >> 0x08) & 0xFF);
            break;
        case 0x0066:
            break;

        // NR21 / NR22
        case 0x0068:
            gba_square_write_register1(&apu->square2,(value >> 0x00) & 0xFF);
            gba_square_write_register2(&apu->square2,(value >> 0x08) & 0xFF);
            break;
        case 0x006A:
            break;

        // NR23 / NR24
        case 0x006C:
            gba_square_write_register3(&apu->square2,(value >> 0x00) & 0xFF);
            gba_square_write_register4(&apu->square2,(value >> 0x08) & 0xFF);
            break;
        case 0x006E:
            break;

        // NR30
        case 0x0070:
            gba_wave_write_register0(&apu->wave,(value >> 0x00) & 0xFF);
            break;
        // NR31 / NR32
        case 0x0072:
            gba_wave_write_register1(&apu->wave,(value >> 0x00) & 0xFF);
            gba_wave_write_register2(&apu->wave,(value >> 0x08) & 0xFF);
            break;

        // NR33 / NR34
        case 0x0074:
            gba_wave_write_register3(&apu->wave,(value >> 0x00) & 0xFF);
            gba_wave_write_register4(&apu->wave,(value >> 0x08) & 0xFF);
            break;
        case 0x0076:
            break;

        // NR41 / NR42
        case 0x0078:
            gba_noise_write_register1(&apu->noise,(value >> 0x00) & 0xFF);
            gba_noise_write_register2(&apu->noise,(value >> 0x08) & 0xFF);
            break;
        case 0x007A:
            break;

        // NR43 / NR44
        case 0x007C:
            gba_noise_write_register3(&apu->noise,(value >> 0x00) & 0xFF);
            gba_noise_write_register4(&apu->noise,(value >> 0x08) & 0xFF);
            break;
        case 0x007E:
            break;

        // NR50 / NR51
        case 0x0080:
            gba_apu_write_psg_master_volume(apu,(value >> 0x00) & 0xFF);
            gba_apu_write_psg_panning(apu,(value >> 0x08) & 0xFF);
            break;
        // Control Mixing / PCM Control
        case 0x0082:
            gba_apu_write_control_mixing(apu,(value >> 0x00) & 0xFF);
            gba_apu_write_pcm_control(apu,(value >> 0x08) & 0xFF);
            break;

        // NR52
        case 0x0084:
            gba_apu_write_control(apu,(value >> 0x00) & 0xFF);
            break;
        case 0x0086:
            break;

        // PWM Control
        case 0x0088:
            apu->bias = value & 0x3FE;
            apu->sampling_rate = (value >> 0x0E) & 0x03;
            break;
        case 0x008A:
            break;

        //Wave RAM
        case 0x0090: case 0x0092:
        case 0x0094: case 0x0096:
        case 0x0098: case 0x009A:
        case 0x009C: case 0x009E:
            gba_wave_write_ram_halfword(&apu->wave,value,address);
            break;

        // PCM1 FIFO
        case 0x00A0: case 0x00A2:
            if(apu->enabled){
                gba_pcm_fifo_push(&apu->pcm1,(value >> 0x00) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm1,(value >> 0x08) & 0xFF);
            }
            break;

        // PCM2 FIFO
        case 0x00A4: case 0x00A6:
            if(apu->enabled){
                gba_pcm_fifo_push(&apu->pcm2,(value >> 0x00) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm2,(value >> 0x08) & 0xFF);
            }
            break;
    }
}

uint16_t gba_apu_read_register_halfword(void* data,uint16_t address){
    gba_apu_t* apu = (gba_apu_t*)data;

    gba_apu_update(apu);

    uint16_t value = gba_memory_bus_halfword(&apu->gba->memory,address);

    switch(address){
        // NR10
        case 0x0060: value = gba_square_read_register0(&apu->square1); break;
        // NR11 / NR12
        case 0x0062:
            value = (
                (gba_square_read_register1(&apu->square1) << 0x00) |
                (gba_square_read_register2(&apu->square1) << 0x08)
            );
            break;

        // NR13 / NR14
        case 0x0064: value = gba_square_read_register4(&apu->square1) << 0x08; break;
        case 0x0066: value = 0x00; break;

        // NR21 / NR22
        case 0x0068:
            value = (
                (gba_square_read_register1(&apu->square2) << 0x00) |
                (gba_square_read_register2(&apu->square2) << 0x08)
            );
            break;
        case 0x006A: value = 0x00; break;

        // NR23 / NR24
        case 0x006C: value = gba_square_read_register4(&apu->square2) << 0x08; break;
        case 0x006E: value = 0x00; break;

        // NR30
        case 0x0070: value = gba_wave_read_register0(&apu->wave); break;
        // NR31 / NR32
        case 0x0072: value = gba_wave_read_register2(&apu->wave) << 0x08; break;

        // NR33 / NR34
        case 0x0074: value = gba_wave_read_register4(&apu->wave) << 0x08; break;
        case 0x0076: value = 0x00; break;

        // NR41 / NR42
        case 0x0078: value = gba_noise_read_register2(&apu->noise) << 0x08; break;
        case 0x007A: value = 0x00; break;

        // NR43 / NR44
        case 0x007C:
            value = (
                (gba_noise_read_register3(&apu->noise) << 0x00) |
                (gba_noise_read_register4(&apu->noise) << 0x08)
            );
            break;
        case 0x007E: value = 0x00; break;

        // NR50 / NR51
        case 0x0080:
            value = (
                (gba_apu_read_psg_master_volume(apu) << 0x00) |
                (gba_apu_read_psg_panning(apu) << 0x08)
            );
            break;
        // Control Mixing / PCM Control
        case 0x0082:
            value = (
                (gba_apu_read_control_mixing(apu) << 0x00) |
                (gba_apu_read_pcm_control(apu) << 0x08)
            );
            break;

        // NR52
        case 0x0084: value = gba_apu_read_control(apu); break;
        case 0x0086: value = 0x00; break;


        // PWM Control
        case 0x0088: value = ((apu->sampling_rate & 0x03) << 0x0E) | (apu->bias & 0x3FE); break;
        case 0x008A: value = 0x00; break;

        //Wave RAM
        case 0x0090: case 0x0092:
        case 0x0094: case 0x0096:
        case 0x0098: case 0x009A:
        case 0x009C: case 0x009E:
            value = gba_wave_read_ram_halfword(&apu->wave,address);
            break;
    }

    return value;
}


void gba_apu_write_register_word(void* data,uint32_t value,uint16_t address){
    gba_apu_t* apu = (gba_apu_t*)data;

    if(!apu->enabled && address < 0x0080) return;

    gba_apu_update(apu);

    switch(address){
        // NR10 / NR11 / NR12
        case 0x0060:
            gba_square_write_register0(&apu->square1,(value >> 0x00) & 0xFF);
            gba_square_write_register1(&apu->square1,(value >> 0x10) & 0xFF);
            gba_square_write_register2(&apu->square1,(value >> 0x18) & 0xFF);
            break;

        // NR13 / NR14
        case 0x0064:
            gba_square_write_register3(&apu->square1,(value >> 0x00) & 0xFF);
            gba_square_write_register4(&apu->square1,(value >> 0x08) & 0xFF);
            break;

        // NR21 / NR22
        case 0x0068:
            gba_square_write_register1(&apu->square2,(value >> 0x00) & 0xFF);
            gba_square_write_register2(&apu->square2,(value >> 0x08) & 0xFF);
            break;

        // NR23 / NR24
        case 0x006C:
            gba_square_write_register3(&apu->square2,(value >> 0x00) & 0xFF);
            gba_square_write_register4(&apu->square2,(value >> 0x08) & 0xFF);
            break;

        // NR30 / NR31 / NR32
        case 0x0070:
            gba_wave_write_register0(&apu->wave,(value >> 0x00) & 0xFF);
            gba_wave_write_register1(&apu->wave,(value >> 0x10) & 0xFF);
            gba_wave_write_register2(&apu->wave,(value >> 0x18) & 0xFF);
            break;

        // NR33 / NR34
        case 0x0074:
            gba_wave_write_register3(&apu->wave,(value >> 0x00) & 0xFF);
            gba_wave_write_register4(&apu->wave,(value >> 0x08) & 0xFF);
            break;

        // NR41 / NR42
        case 0x0078:
            gba_noise_write_register1(&apu->noise,(value >> 0x00) & 0xFF);
            gba_noise_write_register2(&apu->noise,(value >> 0x08) & 0xFF);
            break;

        // NR43 / NR44
        case 0x007C:
            gba_noise_write_register3(&apu->noise,(value >> 0x00) & 0xFF);
            gba_noise_write_register4(&apu->noise,(value >> 0x08) & 0xFF);
            break;

        // NR50 / NR51 / Control Mixing / PCM Control
        case 0x0080:
            if(apu->enabled){
                gba_apu_write_psg_master_volume(apu,(value >> 0x00) & 0xFF);
                gba_apu_write_psg_panning(apu,(value >> 0x08) & 0xFF);
            }
            gba_apu_write_control_mixing(apu,(value >> 0x10) & 0xFF);
            gba_apu_write_pcm_control(apu,(value >> 0x18) & 0xFF);
            break;

        // NR52
        case 0x0084:
            gba_apu_write_control(apu,(value >> 0x00) & 0xFF);
            break;

        // PWM Control
        case 0x0088:
            apu->bias = value & 0x3FE;
            apu->sampling_rate = (value >> 0x0E) & 0x03;
            break;

        //Wave RAM
        case 0x0090:
        case 0x0094:
        case 0x0098:
        case 0x009C:
            gba_wave_write_ram_word(&apu->wave,value,address);
            break;

        // PCM1 FIFO
        case 0x00A0:
            if(apu->enabled){
                gba_pcm_fifo_push(&apu->pcm1,(value >> 0x00) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm1,(value >> 0x08) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm1,(value >> 0x10) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm1,(value >> 0x18) & 0xFF);
            }
            break;

        // PCM2 FIFO
        case 0x00A4:
            if(apu->enabled){
                gba_pcm_fifo_push(&apu->pcm2,(value >> 0x00) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm2,(value >> 0x08) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm2,(value >> 0x10) & 0xFF);
                gba_pcm_fifo_push(&apu->pcm2,(value >> 0x18) & 0xFF);
            }
            break;
    }
}

uint32_t gba_apu_read_register_word(void* data,uint16_t address){
    gba_apu_t* apu = (gba_apu_t*)data;

    gba_apu_update(apu);

    uint32_t value = gba_memory_bus_word(&apu->gba->memory);

    switch(address){
        // NR10 / NR11 / NR12
        case 0x0060:
            value = (
                (gba_square_read_register0(&apu->square1) << 0x00) |
                (gba_square_read_register1(&apu->square1) << 0x10) |
                (gba_square_read_register2(&apu->square1) << 0x18)
            );
            break;

        // NR13 / NR14
        case 0x0064: value = gba_square_read_register4(&apu->square1) << 0x08; break;

        // NR21 / NR22
        case 0x0068:
            value = (
                (gba_square_read_register1(&apu->square2) << 0x00) |
                (gba_square_read_register2(&apu->square2) << 0x08)
            );
            break;

        // NR23 / NR24
        case 0x006C: value = gba_square_read_register4(&apu->square2) << 0x08; break;

        // NR30 / NR31 / NR32
        case 0x0070:
            value = (
                (gba_wave_read_register0(&apu->wave) << 0x00) |
                (gba_wave_read_register2(&apu->wave) << 0x18)
            );
            break;

        // NR33 / NR34
        case 0x0074: value = gba_wave_read_register4(&apu->wave) << 0x08; break;

        // NR41 / NR42
        case 0x0078: value = gba_noise_read_register2(&apu->noise) << 0x08; break;

        // NR43 / NR44
        case 0x007C:
            value = (
                (gba_noise_read_register3(&apu->noise) << 0x00) |
                (gba_noise_read_register4(&apu->noise) << 0x08)
            );
            break;

        // NR50 / NR51 / Control Mixing / PCM Control
        case 0x0080:
            value = (
                (gba_apu_read_psg_master_volume(apu) << 0x00) |
                (gba_apu_read_psg_panning(apu) << 0x08) |
                (gba_apu_read_control_mixing(apu) << 0x10) |
                (gba_apu_read_pcm_control(apu) << 0x18)
            );
            break;

        // NR52
        case 0x0084: value = gba_apu_read_control(apu); break;


        // PWM Control
        case 0x0088: value = ((apu->sampling_rate & 0x03) << 0x0E) | (apu->bias & 0x3FE); break;

        //Wave RAM
        case 0x0090:
        case 0x0094:
        case 0x0098:
        case 0x009C:
            value = gba_wave_read_ram_word(&apu->wave,address);
            break;
    }

    return value;
}



void gba_envelope_write(gba_envelope_t* envelope,uint8_t value,bool *channel_enabled){
    envelope->period = value & 0x07;
    envelope->add_mode = (value & 0x08) != 0x00;
    envelope->initial_volume = (value >> 0x04) & 0x0F;

    if(!envelope->initial_volume && !envelope->add_mode){
        *channel_enabled = false;
    }
}

uint8_t gba_envelope_read(gba_envelope_t* envelope){
    return (
        (envelope->period & 0x07) |
        (envelope->add_mode ? 0x08 : 0x00) |
        ((envelope->initial_volume & 0x0F) << 0x04)
    );
}

void gba_envelope_trigger(gba_envelope_t* envelope){
    envelope->timer = envelope->period;
    envelope->current_volume = envelope->initial_volume;
    envelope->automatic_change = true;
}




void gba_square_clock(gba_square_t* square,uint32_t cycles){
    square->timer -= cycles;

    if(square->timer > 0x00) return;

    square->timer = (0x800 - square->frequency) << 0x04;

    square->duty_pos = (square->duty_pos + 0x01) & 0x07;

    square->duty = square->new_duty;

    square->first_clock = false;

    gba_square_update_output(square);
}


void gba_square_write_register0(gba_square_t* square,uint8_t value){
    gba_sweep_t* sweep = &square->sweep;

    sweep->shift = value & 0x07;
    sweep->period = (value >> 0x04) & 0x07;

    bool new_negate = (value & 0x08) != 0x00;

    if(sweep->negate && !new_negate && sweep->calc_negate){
        square->enabled = false;
    }

    sweep->negate = new_negate;
}

uint8_t gba_square_read_register0(gba_square_t* square){
    return (
        (square->sweep.shift & 0x07) |
        (square->sweep.negate ? 0x08 : 0x00) |
        ((square->sweep.period & 0x07) << 0x04)
    );
}


void gba_square_write_register1(gba_square_t* square,uint8_t value){
    square->length_counter.counter = 0x40 - (value & 0x3F);

    //A alteracao do duty só entra em vigor apos a amostra atual ser concluida
    //Isso é necessario para passar no teste channel_2_duty_delay.gb
    square->new_duty = (value >> 0x06) & 0x03;
}

uint8_t gba_square_read_register1(gba_square_t* square){
    return (square->new_duty & 0x03) << 0x06;
}


void gba_square_write_register2(gba_square_t* square,uint8_t value){
    gba_envelope_write(&square->envelope,value,&square->enabled);

    gba_square_update_output(square);
}

uint8_t gba_square_read_register2(gba_square_t* square){
    return gba_envelope_read(&square->envelope);
}


void gba_square_write_register3(gba_square_t* square,uint8_t value){
    square->frequency = (square->frequency & 0x700) | value;
}


void gba_square_write_register4(gba_square_t* square,uint8_t value){
    square->frequency = ((value & 0x07) << 0x08) | (square->frequency & 0xFF);

    if(value & 0x80){

        square->timer = (0x800 - square->frequency) << 0x04;

        square->enabled = square->envelope.initial_volume || square->envelope.add_mode;

        if(square->length_counter.counter == 0x00){
            square->length_counter.counter = 0x40;
        }

        square->duty = square->new_duty;

        gba_envelope_trigger(&square->envelope);

        if(square->has_sweep){

            square->sweep.enabled = square->sweep.period || square->sweep.shift;
            square->sweep.shadow_frequency = square->frequency;
            square->sweep.timer = square->sweep.period ? square->sweep.period : 0x08;
            square->sweep.calc_negate = false;

            if(square->sweep.shift){
                uint16_t new_frequency = gba_sweep_get_new_frequency(&square->sweep);
                
                square->sweep.calc_negate = square->sweep.negate;

                if(new_frequency > 0x7FF){
                    square->enabled = false;
                }
            }
        }
    }

    square->length_counter.enabled = (value & 0x40) != 0x00;

    gba_square_update_output(square);
}

uint8_t gba_square_read_register4(gba_square_t* square){
    return (square->length_counter.enabled ? 0x40 : 0x00);
}


void gba_square_update_output(gba_square_t* square){
    if(square->enabled){

        uint8_t output = 0;

        if(!square->first_clock){
            output = (square->envelope.current_volume * gba_square_duty_table[square->duty][square->duty_pos]);
        }

        square->output = 7 - output;
    }
}


void gba_square_reset(gba_square_t* square){
    square->enabled = false;

    square->first_clock = true;

    square->panning.right = false;
    square->panning.left = false;

    if(square->has_sweep){
        memset(&square->sweep,0x00,sizeof(square->sweep));
    }

    memset(&square->length_counter,0x00,sizeof(square->length_counter));
    memset(&square->envelope,0x00,sizeof(square->envelope));

    square->new_duty = 0x00;
    square->duty = 0x00;
    square->duty_pos = 0x00;
    square->frequency = 0x00;
    square->timer = (0x800 - square->frequency) << 0x04;

    square->output = 0x00;
}



void gba_wave_clock(gba_wave_t* wave,uint32_t cycles){
    wave->timer -= cycles;

    if(wave->timer > 0x00) return;

    wave->timer = (0x800 - wave->frequency) << 0x03;

    uint8_t* ptr = wave->ram;

    if(!wave->double_banks && wave->bank){
        ptr += 0x10;
    }

    uint8_t n = wave->double_banks ? 0x20 : 0x10;

    wave->sample_buffer = ptr[0] >> 0x04;
    ptr[0] <<= 0x04;

    for(uint8_t i = 0x01; i < n; ++i){
        ptr[i - 1] |= ptr[i] >> 0x04;
        ptr[i] <<= 0x04;
    }

    ptr[n - 0x01] |= wave->sample_buffer;

    gba_wave_update_output(wave);
}


void gba_wave_write_register0(gba_wave_t* wave,uint8_t value){
    wave->double_banks = (value & 0x20) != 0x00;
    wave->bank = (value & 0x40) != 0x00;
    wave->dac_enabled = (value & 0x80) != 0x00;

    if(!wave->dac_enabled && wave->enabled){
        wave->enabled = false;
    }
}

uint8_t gba_wave_read_register0(gba_wave_t* wave){
    return (
        (wave->double_banks ? 0x20 : 0x00) |
        (wave->bank ? 0x40 : 0x00) |
        (wave->dac_enabled ? 0x80 : 0x00)
    );
}


void gba_wave_write_register1(gba_wave_t* wave,uint8_t value){
    wave->length_counter.counter = 0x100 - value;
}


void gba_wave_write_register2(gba_wave_t* wave,uint8_t value){
    wave->volume_code = (value >> 0x05) & 0x03;
    wave->force_volume = (value & 0x80) != 0x00;

    gba_wave_update_output(wave);
}

uint8_t gba_wave_read_register2(gba_wave_t* wave){
    return (
        ((wave->volume_code & 0x03) << 0x05) |
        (wave->force_volume ? 0x80 : 0x00)
    );
}


void gba_wave_write_register3(gba_wave_t* wave,uint8_t value){
    wave->frequency = (wave->frequency & 0x700) | value;
}


void gba_wave_write_register4(gba_wave_t* wave,uint8_t value){
    wave->frequency = ((value & 0x07) << 0x08) | (wave->frequency & 0xFF);

    if(value & 0x80){
        wave->enabled = wave->dac_enabled;

        wave->timer = (0x800 - wave->frequency) << 0x03;

        if(wave->length_counter.counter == 0x00){
            wave->length_counter.counter = 0x100;
        }
    }

    wave->length_counter.enabled = (value & 0x40) != 0x00;

    gba_wave_update_output(wave);
}

uint8_t gba_wave_read_register4(gba_wave_t* wave){
    return (wave->length_counter.enabled ? 0x40 : 0x00);
}


void gba_wave_write_ram_byte(gba_wave_t* wave,uint8_t value,uint16_t address){
    uint8_t index = (!wave->bank << 0x04) | (address & 0x0F);
    wave->ram[index] = value;
}

uint8_t gba_wave_read_ram_byte(gba_wave_t* wave,uint16_t address){
    uint8_t index = (!wave->bank << 0x04) | (address & 0x0F);
    return wave->ram[index];
}


void gba_wave_write_ram_halfword(gba_wave_t* wave,uint16_t value,uint16_t address){
    uint8_t index = (!wave->bank << 0x04) | (address & 0x0E);
    wave->ram[index | 0x00] = (value >> 0x00) & 0xFF;
    wave->ram[index | 0x01] = (value >> 0x08) & 0xFF;
}

uint16_t gba_wave_read_ram_halfword(gba_wave_t* wave,uint16_t address){
    uint8_t index = (!wave->bank << 0x04) | (address & 0x0E);
    return (wave->ram[index | 0x01] << 0x08) | (wave->ram[index | 0x00] << 0x00);
}


void gba_wave_write_ram_word(gba_wave_t* wave,uint32_t value,uint16_t address){
    uint8_t index = (!wave->bank << 0x04) | (address & 0x0C);
    wave->ram[index | 0x00] = (value >> 0x00) & 0xFF;
    wave->ram[index | 0x01] = (value >> 0x08) & 0xFF;
    wave->ram[index | 0x02] = (value >> 0x10) & 0xFF;
    wave->ram[index | 0x03] = (value >> 0x18) & 0xFF;
}

uint32_t gba_wave_read_ram_word(gba_wave_t* wave,uint16_t address){
    uint8_t index = (!wave->bank << 0x04) | (address & 0x0C);
    return (
        (wave->ram[index | 0x00] << 0x00) |
        (wave->ram[index | 0x01] << 0x08) |
        (wave->ram[index | 0x02] << 0x10) |
        (wave->ram[index | 0x03] << 0x18)
    );
}


void gba_wave_update_output(gba_wave_t* wave){
    if(wave->enabled){
        if(wave->force_volume){
            wave->output = 7 - (wave->sample_buffer * 0.75f);
        }
        else{
            wave->output = 7 - (wave->sample_buffer >> gba_wave_volume_shift[wave->volume_code]);
        }
    }
}


void gba_wave_reset(gba_wave_t* wave,bool hardware){
    wave->enabled = false;

    wave->panning.right = false;
    wave->panning.left = false;

    wave->double_banks = false;
    wave->bank = 0x00;
    wave->dac_enabled = false;

    memset(&wave->length_counter,0x00,sizeof(wave->length_counter));

    wave->volume_code = 0x00;
    wave->force_volume = false;

    wave->frequency = 0x00;
    wave->timer = (0x800 - wave->frequency) << 0x03;

    if(hardware){
        memset(&wave->ram,0x00,sizeof(wave->ram));
    }

    wave->sample_buffer = 0x00;

    wave->output = 0x00;
}



void gba_noise_clock(gba_noise_t* noise,uint32_t cycles){
    noise->timer -= cycles;

    if(noise->timer > 0x00) return;

    noise->timer = gba_noise_divisor[noise->divisor_code] << noise->clock_shift;

    //Using a noise channel clock shift of 14 or 15 results in the LFSR receiving no clocks.
    if(noise->clock_shift > 0x0D) return;

    bool bit = ((noise->lfsr & 0x02) ? 0x01 : 0x00) ^ ((noise->lfsr & 0x01) ? 0x01 : 0x00);

    noise->lfsr &= ~0x8000;
    noise->lfsr |= bit ? 0x8000 : 0x0000;

    if(noise->width_mode){
        noise->lfsr &= ~0x0080;
        noise->lfsr |= bit ? 0x0080 : 0x0000;
    }

    noise->lfsr >>= 0x01;

    gba_noise_update_output(noise);
}


void gba_noise_write_register1(gba_noise_t* noise,uint8_t value){
    noise->length_counter.counter = 0x40 - (value & 0x3F);
}


void gba_noise_write_register2(gba_noise_t* noise,uint8_t value){
    gba_envelope_write(&noise->envelope,value,&noise->enabled);

    gba_noise_update_output(noise);
}

uint8_t gba_noise_read_register2(gba_noise_t* noise){
    return gba_envelope_read(&noise->envelope);
}


void gba_noise_write_register3(gba_noise_t* noise,uint8_t value){
    noise->divisor_code = value & 0x07;
    noise->width_mode = (value & 0x08) != 0x00;
    noise->clock_shift = (value >> 0x04) & 0x0F;
}

uint8_t gba_noise_read_register3(gba_noise_t* noise){
    return (
        (noise->divisor_code & 0x07) |
        (noise->width_mode ? 0x08 : 0x00) |
        ((noise->clock_shift & 0x0F) << 0x04)
    );
}


void gba_noise_write_register4(gba_noise_t* noise,uint8_t value){

    if(value & 0x80){

        noise->timer = gba_noise_divisor[noise->divisor_code] << noise->clock_shift;

        noise->enabled = noise->envelope.initial_volume || noise->envelope.add_mode;

        if(noise->length_counter.counter == 0x00){
            noise->length_counter.counter = 0x40;
        }

        gba_envelope_trigger(&noise->envelope);

        noise->lfsr = 0x7FFF;
    }

    noise->length_counter.enabled = (value & 0x40) != 0x00;
}

uint8_t gba_noise_read_register4(gba_noise_t* noise){
    return (noise->length_counter.enabled ? 0x40 : 0x00);
}


void gba_noise_update_output(gba_noise_t* noise){
    if(noise->enabled){
        noise->output = 7 - (noise->envelope.current_volume * !(noise->lfsr & 0x01));
    }
}


void gba_noise_reset(gba_noise_t* noise){
    noise->enabled = false;

    noise->panning.right = false;
    noise->panning.left = false;

    memset(&noise->length_counter,0x00,sizeof(noise->length_counter));
    memset(&noise->envelope,0x00,sizeof(noise->envelope));

    noise->divisor_code = 0x00;
    noise->width_mode = false;
    noise->clock_shift = 0x00;
    noise->lfsr = 0x00;
    noise->timer = gba_noise_divisor[noise->divisor_code] << noise->clock_shift;
    
    noise->output = 0x00;
}



void gba_pcm_clock(gba_apu_t* apu,uint8_t index){
    if(!apu->enabled) return;

    if(apu->pcm1.timer_index == index){

        if(apu->pcm1.fifo_count < 16){
            gba_dma_trigger_channel(&apu->gba->dma,1,gba_dma_fifo_trigger);
        }

        gba_pcm_fifo_pop(&apu->pcm1);
    }

    if(apu->pcm2.timer_index == index){
        
        if(apu->pcm2.fifo_count < 16){
            gba_dma_trigger_channel(&apu->gba->dma,2,gba_dma_fifo_trigger);
        }
        
        gba_pcm_fifo_pop(&apu->pcm2);
    }
}

void gba_pcm_fifo_push(gba_pcm_t* pcm,uint8_t value){
    if(pcm->fifo_count >= 31){
        gba_pcm_fifo_reset(pcm);
        return;
    }

    pcm->fifo[pcm->fifo_back] = value;

    pcm->fifo_back = (pcm->fifo_back + 1) & 31;

    ++pcm->fifo_count;
}

void gba_pcm_fifo_pop(gba_pcm_t* pcm){
    if(!pcm->fifo_count) return;

    pcm->output = pcm->fifo[pcm->fifo_front];
    
    pcm->fifo_front = (pcm->fifo_front + 1) & 31;

    --pcm->fifo_count;
}

void gba_pcm_fifo_reset(gba_pcm_t* pcm){
    pcm->fifo_front = 0;
    pcm->fifo_back = 0;
    pcm->fifo_count = 0;
}

void gba_pcm_reset(gba_pcm_t* pcm){
    pcm->panning.left = false;
    pcm->panning.right = false;
    pcm->timer_index = 0;
    gba_pcm_fifo_reset(pcm);
    pcm->output = 0;
}



void gba_apu_reset(gba_apu_t* apu,bool hardware){
    apu->enabled = false;

    apu->frame_sequencer = 0;

    apu->master_volume.right = 0;
    apu->master_volume.left = 0;
    
    gba_square_reset(&apu->square1);
    gba_square_reset(&apu->square2);
    gba_wave_reset(&apu->wave,hardware);
    gba_noise_reset(&apu->noise);

    if(hardware){
        apu->psg_volume = 0x00;

        apu->pcm1_volume = 0x00;
        apu->pcm2_volume = 0x00;

        apu->bias = 0x00;

        apu->sampling_rate = 0x00;
        apu->sample_period = 0x200 >> apu->sampling_rate;

        gba_pcm_reset(&apu->pcm1);
        gba_pcm_reset(&apu->pcm2);

        apu->last_cycle = 0;

        gba_mixer_frame_reset(&apu->mixer_frame);

        gba_channel_frame_reset(&apu->square1_frame);
        gba_channel_frame_reset(&apu->square2_frame);
        gba_channel_frame_reset(&apu->wave_frame);
        gba_channel_frame_reset(&apu->noise_frame);
        gba_channel_frame_reset(&apu->pcm1_frame);
        gba_channel_frame_reset(&apu->pcm2_frame);

        apu->frame_time = 0;

        ring_buffer_clear(&apu->ring_buffer);

        gba_schedule_add(apu->gba,gba_event_apu_frame_sequencer,gba_apu_frame_sequencer_period);
        gba_schedule_add(apu->gba,gba_event_apu_sample,apu->sample_period);
    }
    else{
        gba_pcm_fifo_reset(&apu->pcm1);
        gba_pcm_fifo_reset(&apu->pcm2);
    }
}


void gba_apu_free(gba_apu_t* apu){
    blip_delete(apu->mixer_frame.blip_left);
    blip_delete(apu->mixer_frame.blip_right);

    blip_delete(apu->square1_frame.blip);
    blip_delete(apu->square2_frame.blip);
    blip_delete(apu->wave_frame.blip);
    blip_delete(apu->noise_frame.blip);
    blip_delete(apu->pcm1_frame.blip);
    blip_delete(apu->pcm2_frame.blip);

    ring_buffer_free(&apu->ring_buffer);
}


void gba_mixer_frame_end(gba_mixer_frame_t* mf){
    blip_end_frame(mf->blip_left,gba_frame_cycles);
    blip_end_frame(mf->blip_right,gba_frame_cycles);

    int left_samples = blip_samples_avail(mf->blip_left);
    int right_samples = blip_samples_avail(mf->blip_right);

    blip_read_samples(mf->blip_left,mf->samples + 0,left_samples,1);
    blip_read_samples(mf->blip_right,mf->samples + 1,right_samples,1);

    mf->samples_count = left_samples + right_samples;
}

void gba_mixer_frame_add_delta(gba_mixer_frame_t* mf,int clock_time,int left_output,int right_output){
    
    if(left_output != mf->last_left_output){
        blip_add_delta(mf->blip_left,clock_time,left_output - mf->last_left_output);
        mf->last_left_output = left_output;
    }

    if(right_output != mf->last_right_output){
        blip_add_delta(mf->blip_right,clock_time,right_output - mf->last_right_output);
        mf->last_right_output = right_output;
    }
}

void gba_mixer_frame_reset(gba_mixer_frame_t* mf){
    blip_clear(mf->blip_left);
    blip_clear(mf->blip_right);

    mf->last_left_output = 0;
    mf->last_right_output = 0;
}


void gba_channel_frame_end(gba_channel_frame_t* cf){
    blip_end_frame(cf->blip,gba_frame_cycles);

    cf->samples_count = blip_samples_avail(cf->blip);

    blip_read_samples(cf->blip,cf->samples,cf->samples_count,0);
}

void gba_channel_frame_add_delta(gba_channel_frame_t* cf,int clock_time,int output){
    if(output != cf->last_output){
        blip_add_delta(cf->blip,clock_time,output - cf->last_output);
        cf->last_output = output;
    }
}

void gba_channel_frame_reset(gba_channel_frame_t* cf){
    blip_clear(cf->blip);

    cf->samples_count = 0;
}
