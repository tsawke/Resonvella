#pragma once
#include "dsp.hpp"
#include <speex/speex_preprocess.h>
#include <signalsmith-stretch.h>
#include <memory>
#include <stdexcept>

namespace resonvella {
// Latency-bearing topology is fixed for one session. Controls construct this
// before stream start. The callback consumes/produces samples without allocation.
class VoiceChain {
public:
    static constexpr std::size_t frame_size=480;
    static constexpr int pitch_window=4096,pitch_interval=256;
    static constexpr int noise_buffer_samples=static_cast<int>(frame_size)*2;
    static constexpr int pitch_buffer_samples=pitch_window+pitch_interval+static_cast<int>(frame_size);
    static constexpr int combined_buffer_samples=pitch_buffer_samples+static_cast<int>(frame_size);
private:
    struct SpeexDeleter { void operator()(SpeexPreprocessState* state) const noexcept { if(state)speex_preprocess_state_destroy(state); } };
    std::unique_ptr<SpeexPreprocessState,SpeexDeleter> denoiser_;
    signalsmith::stretch::SignalsmithStretch<float> pitch_{1};
    VoiceProcessor beauty_;
    Parameters parameters_;
    std::array<float,frame_size> input_{},output_{},shifted_{};
    std::array<spx_int16_t,frame_size> pcm_{};
    std::size_t position_=0;
    int latency_=0;
    bool framed_=false;
    float suppression_=1000,pitch_value_=1000,formant_value_=1000;
    bool compensate_=false;
    void render_frame() {
        if(denoiser_){
            for(std::size_t i=0;i<frame_size;++i)pcm_[i]=static_cast<spx_int16_t>(std::clamp(input_[i],-1.f,0.999969f)*32768.f);
            speex_preprocess_run(denoiser_.get(),pcm_.data());
            for(std::size_t i=0;i<frame_size;++i)input_[i]=pcm_[i]/32768.f;
        }
        if(parameters_.pitch_enabled){
            const float* inputs[]{input_.data()};float* outputs[]{shifted_.data()};
            pitch_.process(inputs,static_cast<int>(frame_size),outputs,static_cast<int>(frame_size));
            for(std::size_t i=0;i<frame_size;++i)output_[i]=beauty_.process(shifted_[i]);
        }else{
            for(std::size_t i=0;i<frame_size;++i)output_[i]=beauty_.process(input_[i]);
        }
    }
public:
    explicit VoiceChain(const Parameters& parameters):parameters_(parameters) {
        if(parameters.noise_suppression){
            denoiser_.reset(speex_preprocess_state_init(static_cast<int>(frame_size),48000));
            if(!denoiser_)throw std::runtime_error("Cannot initialize noise suppression.");
            int yes=1,no=0;
            speex_preprocess_ctl(denoiser_.get(),SPEEX_PREPROCESS_SET_DENOISE,&yes);
            speex_preprocess_ctl(denoiser_.get(),SPEEX_PREPROCESS_SET_AGC,&no);
            // One frame of overlap in this pinned preprocessor configuration.
            latency_+=static_cast<int>(frame_size);
        }
        if(parameters.pitch_enabled){
            pitch_.configure(1,pitch_window,pitch_interval,true);
            pitch_.setFormantBase(0); // Library's automatic fundamental estimate.
            latency_+=pitch_.inputLatency()+pitch_.outputLatency();
        }
        framed_=parameters.noise_suppression||parameters.pitch_enabled;
        if(framed_)latency_+=static_cast<int>(frame_size);
        configure(parameters);
    }
    int latency_samples() const noexcept {return latency_;}
    void configure(const Parameters& p) {
        if(p.noise_suppression!=parameters_.noise_suppression||p.pitch_enabled!=parameters_.pitch_enabled)
            throw std::runtime_error("Effect topology requires a stopped session.");
        parameters_=p;
        if(denoiser_&&p.noise_suppress_db!=suppression_){
            int value=static_cast<int>(std::round(p.noise_suppress_db));
            speex_preprocess_ctl(denoiser_.get(),SPEEX_PREPROCESS_SET_NOISE_SUPPRESS,&value);suppression_=p.noise_suppress_db;
        }
        if(p.pitch_enabled&&(p.pitch_semitones!=pitch_value_||p.formant_semitones!=formant_value_||p.formant_compensation!=compensate_)){
            pitch_.setTransposeSemitones(p.pitch_semitones);
            pitch_.setFormantSemitones(p.formant_semitones,p.formant_compensation);
            pitch_value_=p.pitch_semitones;formant_value_=p.formant_semitones;compensate_=p.formant_compensation;
        }
        auto beauty=p;beauty.muted=false;beauty_.configure(beauty);
    }
    void reset() {
        input_.fill(0);output_.fill(0);shifted_.fill(0);position_=0;beauty_.reset();
        if(parameters_.pitch_enabled)pitch_.reset();
        if(denoiser_){
            // Discard the two overlap buffers without freeing/recreating state.
            pcm_.fill(0);speex_preprocess_run(denoiser_.get(),pcm_.data());
            pcm_.fill(0);speex_preprocess_run(denoiser_.get(),pcm_.data());
            pcm_.fill(0);
        }
    }
    float process(float input) {
        float output=0;
        if(!framed_)output=beauty_.process(input);
        else{
            output=output_[position_];
            input_[position_]=std::isfinite(input)?std::clamp(input,-8.f,8.f):0.f;
            if(++position_==frame_size){render_frame();position_=0;}
        }
        // Final mute covers all pipeline buffers, pitch history and reverb tails.
        return parameters_.muted?0.f:(std::isfinite(output)?std::clamp(output,-ceiling,ceiling):0.f);
    }
};
} // namespace resonvella
