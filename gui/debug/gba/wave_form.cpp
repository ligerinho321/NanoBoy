#include <gui/debug/gba/wave_form.hpp>

void gba_wave_form_t::init(gba_t* _gba){
    gba = _gba;
}

void gba_wave_form_t::uninit(){
    gba_apu_remove_handler(gba,&channel_handler);
}


void gba_wave_form_t::channel_callback(void* userdata){
    gba_wave_form_t* wf = (gba_wave_form_t*)userdata;
    gba_apu_t* apu = &wf->gba->apu;

    memcpy(wf->square1.samples,apu->square1_frame.samples,sizeof(wf->square1.samples));
    wf->square1.count = apu->square1_frame.samples_count;

    memcpy(wf->square2.samples,apu->square2_frame.samples,sizeof(wf->square2.samples));
    wf->square2.count = apu->square2_frame.samples_count;

    memcpy(wf->wave.samples,apu->wave_frame.samples,sizeof(wf->wave.samples));
    wf->wave.count = apu->wave_frame.samples_count;

    memcpy(wf->noise.samples,apu->noise_frame.samples,sizeof(wf->noise.samples));
    wf->noise.count = apu->noise_frame.samples_count;

    memcpy(wf->pcm1.samples,apu->pcm1_frame.samples,sizeof(wf->pcm1.samples));
    wf->pcm1.count = apu->pcm1_frame.samples_count;

    memcpy(wf->pcm2.samples,apu->pcm2_frame.samples,sizeof(wf->pcm2.samples));
    wf->pcm2.count = apu->pcm2_frame.samples_count;
}

float gba_wave_form_t::get_sample_callback(void* userdata,int idx){
    channel_frame_t* cf = (channel_frame_t*)userdata;
    return cf->samples[idx];
}


void gba_wave_form_t::render(){
    if(!open) return;

    if(!gba->cartridge_inserted){
        set_open(false);
        return;
    }

    bool _open = open;

    if(ImGui::Begin("Wave Form",&_open)){
        
        ImGuiStyle& style = ImGui::GetStyle();
        
        ImVec2 table_size = ImGui::GetContentRegionAvail();
        
        float row_height = table_size.y / 6.0f;

        ImVec2 graph_size(-FLT_MIN,row_height - style.CellPadding.y * 2.0f);


        if(ImGui::BeginTable("WavesTable",3,ImGuiTableFlags_None,table_size)){
            
            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn(nullptr,ImGuiTableColumnFlags_WidthStretch);

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Square1");
            ImGui::TableNextColumn();
            ImGui::Checkbox("##CheckboxSquare1",&gba->apu.square1_enabled);
            ImGui::TableNextColumn();
            ImGui::PlotLines(
                "##GraphSquare1",
                get_sample_callback,
                &square1,
                square1.count,
                0,
                nullptr,
                gba_audio_psg_min_output,
                gba_audio_psg_max_output,
                graph_size
            );

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Square2");
            ImGui::TableNextColumn();
            ImGui::Checkbox("##CheckboxSquare2",&gba->apu.square2_enabled);
            ImGui::TableNextColumn();
            ImGui::PlotLines(
                "##GraphSquare2",
                get_sample_callback,
                &square2,
                square2.count,
                0,
                nullptr,
                gba_audio_psg_min_output,
                gba_audio_psg_max_output,
                graph_size
            );
            

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Wave");
            ImGui::TableNextColumn();
            ImGui::Checkbox("##CheckboxWave",&gba->apu.wave_enabled);
            ImGui::TableNextColumn();
            ImGui::PlotLines(
                "##GraphWave",
                get_sample_callback,
                &wave,
                wave.count,
                0,
                nullptr,
                gba_audio_psg_min_output,
                gba_audio_psg_max_output,
                graph_size
            );


            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Noise");
            ImGui::TableNextColumn();
            ImGui::Checkbox("##CheckboxNoise",&gba->apu.noise_enabled);
            ImGui::TableNextColumn();
            ImGui::PlotLines(
                "##GraphNoise",
                get_sample_callback,
                &noise,
                noise.count,
                0,
                nullptr,
                gba_audio_psg_min_output,
                gba_audio_psg_max_output,
                graph_size
            );

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("PCM1");
            ImGui::TableNextColumn();
            ImGui::Checkbox("##CheckboxPCM1",&gba->apu.pcm1_enabled);
            ImGui::TableNextColumn();
            ImGui::PlotLines(
                "##GraphPCM1",
                get_sample_callback,
                &pcm1,
                pcm1.count,
                0,
                nullptr,
                gba_audio_pcm_min_output,
                gba_audio_pcm_max_output,
                graph_size
            );

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("PCM2");
            ImGui::TableNextColumn();
            ImGui::Checkbox("##CheckboxPCM2",&gba->apu.pcm2_enabled);
            ImGui::TableNextColumn();
            ImGui::PlotLines(
                "##GraphPCM2",
                get_sample_callback,
                &pcm2,
                pcm2.count,
                0,
                nullptr,
                gba_audio_pcm_min_output,
                gba_audio_pcm_max_output,
                graph_size
            );

            ImGui::EndTable();   
        }
    }
    ImGui::End();

    if(!_open){
        set_open(false);
    }
}


void gba_wave_form_t::clear(){
    square1.count = 0;
    square2.count = 0;
    wave.count = 0;
    noise.count = 0;
    pcm1.count = 0;
    pcm2.count = 0;
}

void gba_wave_form_t::set_open(bool _open) noexcept {
    if(open == _open) return;

    open = _open;

    if(open){
        gba_apu_add_handler(gba,&channel_handler);
    }
    else{
        gba_apu_remove_handler(gba,&channel_handler);
    }
};