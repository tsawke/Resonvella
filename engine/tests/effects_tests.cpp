#include "resonvella/voice_chain.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <vector>
#ifdef _WIN32
#include <malloc.h>
#endif

thread_local bool audit_allocations=false;
thread_local std::size_t cpp_allocations=0;
void* operator new(std::size_t size){if(audit_allocations)++cpp_allocations;if(void* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
void* operator new(std::size_t size,std::align_val_t align){
    if(audit_allocations)++cpp_allocations;
#ifdef _WIN32
    void* p=_aligned_malloc(size,static_cast<std::size_t>(align));
#else
    void* p=std::aligned_alloc(static_cast<std::size_t>(align),(size+static_cast<std::size_t>(align)-1)/static_cast<std::size_t>(align)*static_cast<std::size_t>(align));
#endif
    if(!p)throw std::bad_alloc();return p;
}
void operator delete(void* p,std::align_val_t)noexcept{
#ifdef _WIN32
    _aligned_free(p);
#else
    std::free(p);
#endif
}
void operator delete(void* p,std::size_t,std::align_val_t align)noexcept{::operator delete(p,align);}

using namespace resonvella;
void require(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
Parameters neutral(){Parameters p;p.muted=false;p.highpass=false;p.compressor=false;p.reverb=0;p.warmth_db=p.presence_db=p.air_db=0;return p;}
double power_at(const std::vector<float>& samples,double hz){
    const double coefficient=2*std::cos(2*std::numbers::pi*hz/48000);double a=0,b=0;
    for(float x:samples){const double next=x+coefficient*a-b;b=a;a=next;}
    return a*a+b*b-coefficient*a*b;
}
double dominant(const std::vector<float>& samples,int low,int high){
    double peak=-1;int frequency=0;
    for(int f=low;f<=high;++f){const double energy=power_at(samples,f);if(energy>peak){peak=energy;frequency=f;}}
    return frequency;
}
int main(){
    try{
        auto p=neutral();p.noise_suppression=true;p.noise_suppress_db=-24;
        VoiceChain denoise(p);std::mt19937 random(7);std::uniform_real_distribution<float> noise(-0.02f,0.02f);
        double before=0,after=0;
        for(int i=0;i<48000*5;++i){const float x=noise(random),y=denoise.process(x);require(std::isfinite(y),"Denoise returned non-finite output");if(i>=48000*4){before+=x*x;after+=y*y;}}
        const double attenuation=10*std::log10(before/std::max(after,1e-20));
        std::cout<<"Stationary synthetic noise attenuation: "<<attenuation<<" dB; reported latency "<<denoise.latency_samples()<<" samples\n";
        require(attenuation>6,"Denoise failed to attenuate stationary synthetic noise");

        for(const bool compensate:{false,true})for(const float semitones:{-12.f,7.f,12.f}){
            p=neutral();p.pitch_enabled=true;p.pitch_semitones=semitones;p.formant_compensation=compensate;
            VoiceChain pitch(p);std::vector<float> samples(48000);
            cpp_allocations=0;audit_allocations=true;
            for(int i=0;i<48000*3;++i){float y=pitch.process(0.2f*std::sin(2*std::numbers::pi_v<float>*220*i/48000));if(i>=48000*2)samples[i-48000*2]=y;}
            audit_allocations=false;
            require(cpp_allocations==0,"Pitch process allocated C++ heap memory");
            const double expected=220*std::pow(2.,semitones/12.),observed=dominant(samples,80,500);
            std::cout<<"Pitch "<<semitones<<" st (compensation "<<compensate<<"): expected "<<expected<<" Hz, measured "<<observed<<" Hz; latency "<<pitch.latency_samples()<<" samples\n";
            require(std::abs(observed-expected)<2,"Pitch output frequency outside tolerance");
            require(pitch.latency_samples()==VoiceChain::pitch_buffer_samples,"Reported pitch buffer hint mismatch");
        }

        double centroids[2]{};
        for(int direction=0;direction<2;++direction){
            p=neutral();p.pitch_enabled=true;p.formant_semitones=direction?6.f:-6.f;
            VoiceChain formant(p);std::vector<float> samples(48000);
            for(int i=0;i<48000*3;++i){
                float x=0;
                for(int harmonic=1;harmonic<=30;++harmonic){float f=harmonic*120.f;float shape=std::exp(-std::pow((f-600)/220,2.f))+0.6f*std::exp(-std::pow((f-1700)/320,2.f));x+=shape*0.04f*std::sin(2*std::numbers::pi_v<float>*f*i/48000);}
                const float y=formant.process(x);if(i>=48000*2)samples[i-48000*2]=y;
            }
            double total=0,weighted=0;
            for(int harmonic=2;harmonic<=30;++harmonic){const double f=harmonic*120,energy=power_at(samples,f);total+=energy;weighted+=f*energy;}
            centroids[direction]=weighted/std::max(total,1e-20);
        }
        std::cout<<"Synthetic vowel harmonic centroid, -6/+6 st formant: "<<centroids[0]<<" / "<<centroids[1]<<" Hz\n";
        require(centroids[1]>centroids[0]+100,"Formant control did not shift the synthetic spectral envelope");

        p=neutral();p.noise_suppression=true;p.pitch_enabled=true;p.reverb=0.25f;
        VoiceChain combined(p);require(combined.latency_samples()==VoiceChain::combined_buffer_samples,"Combined buffer hint mismatch");cpp_allocations=0;audit_allocations=true;
        bool finite=true,within_ceiling=true,mute_silent=true;
        for(int i=0;i<48000;++i){
            if(i==12000){p.formant_semitones=3;p.pitch_semitones=-4;p.noise_suppress_db=-20;combined.configure(p);}
            float y=combined.process(i%239==0?std::numeric_limits<float>::infinity():0.2f*std::sin(i*0.04f));finite=finite&&std::isfinite(y);within_ceiling=within_ceiling&&std::abs(y)<=ceiling;
        }
        p.muted=true;combined.configure(p);
        for(int i=0;i<2400;++i)mute_silent=mute_silent&&combined.process(0.2f)==0;
        combined.reset();p.muted=false;combined.configure(p);
        float residual=0;for(int i=0;i<9600;++i)residual=std::max(residual,std::abs(combined.process(0)));
        audit_allocations=false;
        require(cpp_allocations==0,"Combined process/control/reset allocated C++ heap memory");
        require(finite&&within_ceiling,"Combined effects produced invalid output");
        require(mute_silent,"Mute leaked buffered pitch or reverb audio");
        require(residual<0.0001f,"Reset replayed previous audio");
        std::cout<<"PASS: noise/pitch/formant, bounded combined output, final mute, reset, zero observed C++ callback allocations\n";
        return 0;
    }catch(const std::exception& error){audit_allocations=false;std::cerr<<error.what()<<'\n';return 1;}
}
