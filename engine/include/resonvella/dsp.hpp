#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

namespace resonvella {
inline constexpr float sample_rate = 48000.f;
inline constexpr float ceiling = 0.89125094f; // -1 dBFS sample ceiling, not a true-peak limiter.
inline float db_gain(float db) noexcept { return std::pow(10.f, db / 20.f); }
inline float level_db(float peak) noexcept { return 20.f * std::log10(std::max(peak, 0.000001f)); }

struct Parameters {
    float gain_db = 0.f;
    float warmth_db = 1.5f;
    float presence_db = 2.f;
    float air_db = 1.f;
    float reverb = 0.12f;
    float music_db = -12.f;
    float noise_suppress_db = -18.f;
    float pitch_semitones = 0.f;
    float formant_semitones = 0.f;
    bool noise_suppression = false;
    bool pitch_enabled = false;
    bool formant_compensation = true;
    bool muted = true;
    bool highpass = true;
    bool compressor = true;
    bool robot = false;
};

class Biquad {
    float b0_=1, b1_=0, b2_=0, a1_=0, a2_=0, z1_=0, z2_=0;
public:
    void coefficients(float b0, float b1, float b2, float a0, float a1, float a2) noexcept {
        b0_=b0/a0; b1_=b1/a0; b2_=b2/a0; a1_=a1/a0; a2_=a2/a0;
    }
    void highpass(float hz) noexcept {
        const float w = 2*std::numbers::pi_v<float>*hz/sample_rate;
        const float c = std::cos(w), a = std::sin(w)/(2*0.70710678f);
        coefficients((1+c)/2, -(1+c), (1+c)/2, 1+a, -2*c, 1-a);
    }
    void peak(float hz, float q, float gain) noexcept {
        const float A=std::pow(10.f,gain/40.f), w=2*std::numbers::pi_v<float>*hz/sample_rate;
        const float a=std::sin(w)/(2*q), c=std::cos(w);
        coefficients(1+a*A,-2*c,1-a*A,1+a/A,-2*c,1-a/A);
    }
    float process(float x) noexcept {
        const float y=b0_*x+z1_;
        z1_=b1_*x-a1_*y+z2_; z2_=b2_*x-a2_*y;
        return y;
    }
    void reset() noexcept { z1_=z2_=0; }
};

// An original, bounded mono reverb. Four parallel feedback combs and one allpass.
// Delay storage is allocated with the processor, never in process().
class Reverb {
    std::array<std::array<float, 2304>, 4> delays_{};
    std::array<std::size_t,4> index_{};
    std::array<float,4> damp_{};
    std::array<float,337> allpass_{};
    std::size_t allpass_index_=0;
public:
    float process(float x) noexcept {
        constexpr std::array<std::size_t,4> lengths{1557,1617,1789,1999};
        float sum=0;
        for (std::size_t i=0;i<4;++i) {
            float delayed=delays_[i][index_[i]];
            damp_[i]=delayed*0.4f+damp_[i]*0.6f;
            delays_[i][index_[i]]=x*0.22f+damp_[i]*0.72f;
            index_[i]=(index_[i]+1)%lengths[i]; sum+=delayed*0.25f;
        }
        const float old=allpass_[allpass_index_], y=old-sum*0.5f;
        allpass_[allpass_index_]=sum+old*0.5f;
        allpass_index_=(allpass_index_+1)%allpass_.size();
        return y;
    }
    void reset() noexcept { for(auto& d:delays_)d.fill(0); index_.fill(0);damp_.fill(0);allpass_.fill(0);allpass_index_=0; }
};

class VoiceProcessor {
    Biquad highpass_, warmth_, presence_, air_;
    Reverb reverb_;
    Parameters parameters_{};
    float smooth_gain_=1, smooth_wet_=0, envelope_=0, compression_gain_=1, phase_=0;
public:
    VoiceProcessor() noexcept { highpass_.highpass(80); configure(parameters_); }
    void configure(const Parameters& p) noexcept {
        parameters_=p;
        warmth_.peak(180,0.7f,p.warmth_db); presence_.peak(3200,0.8f,p.presence_db); air_.peak(9000,0.6f,p.air_db);
    }
    void reset() noexcept { highpass_.reset();warmth_.reset();presence_.reset();air_.reset();reverb_.reset();envelope_=0;compression_gain_=1;phase_=0; }
    float process(float input) noexcept {
        float x=std::isfinite(input)?input:0.f;
        x=std::clamp(x,-8.f,8.f);
        smooth_gain_+=(db_gain(parameters_.gain_db)-smooth_gain_)*0.00208f;
        smooth_wet_+=(parameters_.reverb-smooth_wet_)*0.00104f;
        x*=smooth_gain_;
        if(parameters_.highpass)x=highpass_.process(x);
        x=air_.process(presence_.process(warmth_.process(x)));
        const float magnitude=std::abs(x);
        const float coefficient=magnitude>envelope_?0.00208f:0.000174f;
        envelope_+=(magnitude-envelope_)*coefficient;
        float target=1.f;
        if(parameters_.compressor) {
            const float over=std::max(0.f,level_db(envelope_)+18.f);
            target=db_gain(-over*(1.f-1.f/3.f));
        }
        compression_gain_+=(target-compression_gain_)*0.00139f;
        x*=compression_gain_;
        if(parameters_.robot)x*=std::sin(phase_);
        phase_+=2*std::numbers::pi_v<float>*70.f/sample_rate;
        if(phase_>2*std::numbers::pi_v<float>)phase_-=2*std::numbers::pi_v<float>;
        const float wet=reverb_.process(x);
        x=x*(1-smooth_wet_)+wet*smooth_wet_;
        // Mute is last, so a reverb tail can never bypass it.
        return parameters_.muted?0.f:std::clamp(x,-ceiling,ceiling);
    }
};

class DriftBuffer {
    std::array<float,16384> data_{};
    std::size_t read_=0, write_=0, count_=0;
    double position_=0;
public:
    std::uint64_t overflows=0, underruns=0;
    static constexpr std::size_t target=960;
    std::size_t size() const noexcept {return count_;}
    void clear() noexcept {read_=write_=count_=0;position_=0;}
    void push(float x) noexcept {
        if(count_==data_.size()){ ++overflows; clear(); }
        data_[write_]=x;write_=(write_+1)%data_.size();++count_;
    }
    float pop(double ratio) noexcept {
        if(count_<2){++underruns;return 0;}
        float out=data_[read_]+(data_[(read_+1)%data_.size()]-data_[read_])*static_cast<float>(position_);
        position_+=ratio;
        while(position_>=1&&count_>1){read_=(read_+1)%data_.size();--count_;position_-=1;}
        // A shortage loses the interpolation history; never extrapolate stale speech.
        if(position_>=1){position_=0;++underruns;}
        return out;
    }
};
} // namespace resonvella
