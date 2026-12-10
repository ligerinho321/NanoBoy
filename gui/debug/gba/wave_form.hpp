#pragma once

#include <gui/utils/utils.hpp>

class gba_wave_form_t {
private:
    struct channel_frame_t {
        int16_t samples[gba_audio_frame_samples];
        int count;
    };

    gba_t* gba = nullptr;

    channel_frame_t square1;
    channel_frame_t square2;
    channel_frame_t wave;
    channel_frame_t noise;
    channel_frame_t pcm1;
    channel_frame_t pcm2;

    gba_apu_handler_t channel_handler{
        .callback = channel_callback,
        .userdata = this,
        .next = nullptr
    };

    bool open = false;

    static void channel_callback(void* userdata);
    static float get_sample_callback(void* userdata,int idx);
public:
    void init(gba_t* _gba);
    void uninit();

    void render();
    
    void clear();

    void set_open(bool _open) noexcept;

    bool get_open() const noexcept {
        return open;
    }
};