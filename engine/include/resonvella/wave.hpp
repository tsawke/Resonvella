#pragma once
#include "dsp.hpp"
#include <bit>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace resonvella {
inline std::filesystem::path utf8_path(const std::string& value) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(value.data()),value.size()));
}
inline std::vector<float> read_wave(const std::string& path) {
    const auto file=utf8_path(path);
    const auto bytes=std::filesystem::file_size(file);
    if(bytes<44||bytes>160*1024*1024)throw std::runtime_error("WAV file must be smaller than 160 MB.");
    std::ifstream stream(file,std::ios::binary);
    std::vector<unsigned char> data(static_cast<std::size_t>(bytes));
    if(!stream.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(bytes)))throw std::runtime_error("Cannot read WAV file.");
    auto u16=[&](std::size_t i){return static_cast<unsigned>(data.at(i))|(static_cast<unsigned>(data.at(i+1))<<8);};
    auto u32=[&](std::size_t i){return static_cast<std::uint32_t>(u16(i))|(static_cast<std::uint32_t>(u16(i+2))<<16);};
    auto tag=[&](std::size_t i,const char* text){return i+4<=data.size()&&std::memcmp(data.data()+i,text,4)==0;};
    if(!tag(0,"RIFF")||!tag(8,"WAVE"))throw std::runtime_error("Choose a RIFF/WAVE file.");
    unsigned format=0,channels=0,rate=0,bits=0,align=0;
    std::size_t offset=0,length=0;
    for(std::size_t i=12;i+8<=data.size();) {
        const std::size_t size=u32(i+4),body=i+8;
        if(size>data.size()-body)throw std::runtime_error("Truncated WAV chunk.");
        if(tag(i,"fmt ")&&size>=16){format=u16(body);channels=u16(body+2);rate=u32(body+4);align=u16(body+12);bits=u16(body+14);}
        if(tag(i,"data")&&!offset){offset=body;length=size;}
        i=body+size+(size&1);
    }
    if(!offset||!length||channels<1||channels>2||rate<8000||rate>192000||!((format==1&&bits==16)||(format==3&&bits==32))||align!=channels*bits/8||length%align)
        throw std::runtime_error("Use mono/stereo PCM16 or float32 WAV (8–192 kHz).");
    const auto input_frames=length/align;
    const auto output_frames=static_cast<std::size_t>(static_cast<double>(input_frames)*sample_rate/rate);
    if(output_frames==0||output_frames>48000*300)throw std::runtime_error("Choose a WAV between one frame and five minutes.");
    auto sample=[&](std::size_t frame,unsigned channel){
        const auto pos=offset+std::min(frame,input_frames-1)*align+(channels==1?0:channel*bits/8);
        if(format==1)return static_cast<float>(static_cast<std::int16_t>(u16(pos)))/32768.f;
        float value=std::bit_cast<float>(u32(pos));return std::isfinite(value)?std::clamp(value,-1.f,1.f):0.f;
    };
    std::vector<float> output(output_frames*2);
    for(std::size_t i=0;i<output_frames;++i){
        const double position=static_cast<double>(i)*rate/sample_rate;
        const auto base=static_cast<std::size_t>(position);const float fraction=static_cast<float>(position-base);
        for(unsigned c=0;c<2;++c)output[i*2+c]=std::lerp(sample(base,c),sample(base+1,c),fraction);
    }
    return output;
}
inline void write_wave(const std::filesystem::path& file,const std::vector<float>& mono) {
    std::ofstream out(file,std::ios::binary);
    if(!out)throw std::runtime_error("Cannot create WAV output.");
    auto word=[&](std::uint32_t value,int bytes){for(int i=0;i<bytes;++i)out.put(static_cast<char>((value>>(8*i))&255));};
    out.write("RIFF",4);word(36+static_cast<std::uint32_t>(mono.size()*2),4);out.write("WAVEfmt ",8);word(16,4);word(1,2);word(1,2);word(48000,4);word(96000,4);word(2,2);word(16,2);out.write("data",4);word(static_cast<std::uint32_t>(mono.size()*2),4);
    for(float x:mono)word(static_cast<std::uint16_t>(static_cast<std::int16_t>(std::clamp(x,-1.f,1.f)*32767)),2);
    if(!out)throw std::runtime_error("WAV write failed.");
}
} // namespace resonvella
