#include "resonvella/dsp.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace resonvella;
void require(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
int main(){
    try {
        VoiceProcessor voice;
        for(int i=0;i<48000;++i)require(voice.process(0.9f)==0,"Default mute leaked audio");
        Parameters p; p.muted=false;p.gain_db=24;p.reverb=0.3f;
        voice.configure(p);
        float energy=0;
        for(int i=0;i<96000;++i){
            float x=voice.process(i%113==0?std::numeric_limits<float>::quiet_NaN():std::sin(i*0.05f));
            require(std::isfinite(x),"Non-finite DSP output");
            require(std::abs(x)<=ceiling+0.00001f,"Limiter exceeded sample ceiling"); energy+=x*x;
        }
        require(energy>1,"Unmuted processor produced no signal");
        p.muted=true;voice.configure(p);
        for(int i=0;i<48000;++i)require(voice.process(0.1f)==0,"Mute leaked reverb tail");
        VoiceProcessor dc;p={};p.muted=false;p.compressor=false;p.reverb=0;p.warmth_db=p.presence_db=p.air_db=0;dc.configure(p);
        float final=0;for(int i=0;i<48000;++i)final=dc.process(0.25f);
        require(std::abs(final)<0.001f,"Highpass failed DC rejection");
        DriftBuffer buffer;
        require(buffer.pop(1)==0,"Empty queue failed silence");
        for(int i=0;i<20000;++i)buffer.push(0.25f);
        require(buffer.overflows>0&&buffer.size()<=16384,"Queue exceeded capacity");
        for(int i=0;i<40000;++i)require(std::isfinite(buffer.pop(1.003)),"Drift correction produced invalid sample");
        std::cout<<"PASS: default mute, tail mute, finite output, ceiling, DC rejection, bounded drift buffer\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
