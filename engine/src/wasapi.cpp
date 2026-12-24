#include "resonvella/wasapi.hpp"
#include "resonvella/wave.hpp"
#include "resonvella/voice_chain.hpp"
#include "resonvella/broadcast_queue.hpp"
#include <future>
#include <Windows.h>
#include <audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>
#include <initguid.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <chrono>

namespace resonvella {
using Microsoft::WRL::ComPtr;
namespace {
void check(HRESULT hr,const char* action) {
    if(FAILED(hr)){std::ostringstream message;message<<action<<" (HRESULT 0x"<<std::hex<<static_cast<unsigned long>(hr)<<").";throw std::runtime_error(message.str());}
}
std::string utf8(const wchar_t* value) {
    if(!value)return {};
    int bytes=WideCharToMultiByte(CP_UTF8,0,value,-1,nullptr,0,nullptr,nullptr);
    if(bytes<=1)return {};
    std::string result(static_cast<std::size_t>(bytes),0);
    WideCharToMultiByte(CP_UTF8,0,value,-1,result.data(),bytes,nullptr,nullptr);result.pop_back();return result;
}
std::wstring wide(const std::string& value) {
    const int length=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0);
    if(length<=0)throw std::runtime_error("Invalid endpoint identifier.");
    std::wstring result(static_cast<std::size_t>(length),0);
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),result.data(),length);return result;
}
class ComScope {
public:
    ComScope(){check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"COM initialization failed");}
    ~ComScope(){CoUninitialize();}
};
struct Handle {
    HANDLE value=nullptr;
    Handle():value(CreateEventW(nullptr,FALSE,FALSE,nullptr)){if(!value)throw std::runtime_error("Cannot create audio event.");}
    ~Handle(){if(value)CloseHandle(value);}
};
struct Client {
    ComPtr<IAudioClient> audio;
    Handle event;
    bool started=false;
    ~Client(){if(started)audio->Stop();}
    UINT32 initialize(IMMDeviceEnumerator* enumerator,const std::string& id,bool capture) {
        ComPtr<IMMDevice> device;check(enumerator->GetDevice(wide(id).c_str(),&device),"Selected endpoint is unavailable");
        check(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(audio.GetAddressOf())),"Cannot activate endpoint");
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;format.nChannels=capture?1:2;format.nSamplesPerSec=48000;format.wBitsPerSample=32;format.nBlockAlign=format.nChannels*4;format.nAvgBytesPerSec=format.nSamplesPerSec*format.nBlockAlign;
        const DWORD flags=AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY|AUDCLNT_STREAMFLAGS_NOPERSIST;
        check(audio->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,200000,0,&format,nullptr),"Cannot open 48 kHz shared stream");
        check(audio->SetEventHandle(event.value),"Cannot attach audio event");
        UINT32 frames=0;check(audio->GetBufferSize(&frames),"Cannot query endpoint buffer");return frames;
    }
    void start(){check(audio->Start(),"Cannot start audio endpoint");started=true;}
};
struct RealtimeScope {
    HANDLE handle=nullptr;
    RealtimeScope(){DWORD index=0;handle=AvSetMmThreadCharacteristicsW(L"Pro Audio",&index);}
    ~RealtimeScope(){if(handle)AvRevertMmThreadCharacteristics(handle);}
};
#include "broadcast_sink.inc"
float numeric(const Json& object,const char* name,float current,float low,float high){
    if(!object.contains(name))return current;
    if(!object.at(name).is_number())throw std::runtime_error(std::string(name)+" must be numeric.");
    const float v=object.at(name).get<float>();
    if(!std::isfinite(v)||v<low||v>high)throw std::runtime_error(std::string(name)+" is outside the supported range.");return v;
}
bool boolean(const Json& object,const char* name,bool current){
    if(!object.contains(name))return current;
    if(!object.at(name).is_boolean())throw std::runtime_error(std::string(name)+" must be boolean.");return object.at(name).get<bool>();
}
}

Json enumerate_devices(){
    ComScope scope;
    ComPtr<IMMDeviceEnumerator> enumerator;check(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&enumerator)),"Device enumeration failed");
    Json devices=Json::array();
    for(const auto flow:{eCapture,eRender}){
        std::string default_id;
        ComPtr<IMMDevice> default_device;
        if(SUCCEEDED(enumerator->GetDefaultAudioEndpoint(flow,eMultimedia,&default_device))){LPWSTR id=nullptr;if(SUCCEEDED(default_device->GetId(&id))){default_id=utf8(id);CoTaskMemFree(id);}}
        ComPtr<IMMDeviceCollection> collection;check(enumerator->EnumAudioEndpoints(flow,DEVICE_STATE_ACTIVE,&collection),"Cannot enumerate active endpoints");
        UINT count=0;check(collection->GetCount(&count),"Cannot count endpoints");
        for(UINT i=0;i<count;++i){
            ComPtr<IMMDevice> device;check(collection->Item(i,&device),"Cannot read endpoint");
            LPWSTR raw=nullptr;check(device->GetId(&raw),"Cannot read endpoint ID");const std::string id=utf8(raw);CoTaskMemFree(raw);
            ComPtr<IPropertyStore> properties;std::string name=id;
            if(SUCCEEDED(device->OpenPropertyStore(STGM_READ,&properties))){PROPVARIANT v;PropVariantInit(&v);if(SUCCEEDED(properties->GetValue(PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR)name=utf8(v.pwszVal);PropVariantClear(&v);}
            devices.push_back({{"id",id},{"name",name},{"direction",flow==eCapture?"capture":"render"},{"is_default",id==default_id}});
        }
    }
    for(auto& device:devices){
        device["virtual_peer_id"]="";
        if(device["direction"]!="render")continue;
        const auto name=device["name"].get<std::string>();std::string expected;
        if(name.starts_with("CABLE Input"))expected="CABLE Output";
        else if(name.starts_with("Resonvella Input"))expected="Resonvella Microphone";
        else if(name.starts_with("MicDeck Driver Input"))expected="MicDeck Virtual Microphone";
        if(expected.empty())continue;
        for(const auto& peer:devices)if(peer["direction"]=="capture"&&peer["name"].get<std::string>().starts_with(expected)){device["virtual_peer_id"]=peer["id"];break;}
    }
    return devices;
}
AudioEngine::~AudioEngine(){stop();}
Parameters AudioEngine::parameters()const noexcept {
    Parameters p;p.gain_db=gain_.load();p.warmth_db=warmth_.load();p.presence_db=presence_.load();p.air_db=air_.load();p.reverb=reverb_.load();p.music_db=music_db_.load();p.muted=muted_.load();p.highpass=highpass_.load();p.compressor=compressor_.load();p.robot=robot_.load();p.noise_suppression=noise_suppression_;p.noise_suppress_db=noise_db_;p.pitch_enabled=pitch_enabled_;p.pitch_semitones=pitch_semitones_;p.formant_semitones=formant_semitones_;p.formant_compensation=formant_compensation_;return p;
}
void AudioEngine::update_parameters(const Json& input){
    if(!input.is_object())throw std::runtime_error("Parameters must be an object.");
    static const std::array<const char*,20> allowed{"gain_db","warmth_db","presence_db","air_db","reverb","music_db","muted","highpass","compressor","robot","monitor","music_loop","noise_suppression","noise_suppress_db","pitch_enabled","pitch_semitones","formant_semitones","formant_compensation","broadcast_enabled","broadcast_music"};
    for(auto it=input.begin();it!=input.end();++it)if(std::none_of(allowed.begin(),allowed.end(),[&](const char* key){return it.key()==key;}))throw std::runtime_error("Unknown parameter: "+it.key());
    auto p=parameters();p.gain_db=numeric(input,"gain_db",p.gain_db,-24,24);p.warmth_db=numeric(input,"warmth_db",p.warmth_db,-6,6);p.presence_db=numeric(input,"presence_db",p.presence_db,-6,6);p.air_db=numeric(input,"air_db",p.air_db,-6,6);p.reverb=numeric(input,"reverb",p.reverb,0,0.35f);p.music_db=numeric(input,"music_db",p.music_db,-60,0);
    p.muted=boolean(input,"muted",p.muted);p.highpass=boolean(input,"highpass",p.highpass);p.compressor=boolean(input,"compressor",p.compressor);p.robot=boolean(input,"robot",p.robot);
    p.noise_suppression=boolean(input,"noise_suppression",p.noise_suppression);p.pitch_enabled=boolean(input,"pitch_enabled",p.pitch_enabled);p.formant_compensation=boolean(input,"formant_compensation",p.formant_compensation);
    p.noise_suppress_db=numeric(input,"noise_suppress_db",p.noise_suppress_db,-40,-6);p.pitch_semitones=numeric(input,"pitch_semitones",p.pitch_semitones,-12,12);p.formant_semitones=numeric(input,"formant_semitones",p.formant_semitones,-6,6);
    const bool topology_changed=p.noise_suppression!=noise_suppression_||p.pitch_enabled!=pitch_enabled_;
    if(topology_changed&&(state_==1||state_==2))throw std::runtime_error("Stop audio before enabling or disabling noise suppression or pitch processing.");
    const bool monitor=boolean(input,"monitor",monitor_.load()),loop=boolean(input,"music_loop",music_loop_.load());
    const bool broadcast_enabled=boolean(input,"broadcast_enabled",broadcast_enabled_),broadcast_music=boolean(input,"broadcast_music",broadcast_music_);
    if(broadcast_enabled&&(state_==1||state_==2)&&broadcast_id_.empty())throw std::runtime_error("Select a virtual microphone feed before enabling broadcast.");
    // Validate every field before publishing any update.
    gain_=p.gain_db;warmth_=p.warmth_db;presence_=p.presence_db;air_=p.air_db;reverb_=p.reverb;music_db_=p.music_db;highpass_=p.highpass;compressor_=p.compressor;robot_=p.robot;monitor_=monitor;music_loop_=loop;muted_=p.muted;
    noise_db_=p.noise_suppress_db;pitch_semitones_=p.pitch_semitones;formant_semitones_=p.formant_semitones;formant_compensation_=p.formant_compensation;noise_suppression_=p.noise_suppression;pitch_enabled_=p.pitch_enabled;
    if(topology_changed)algorithm_latency_=-1;
    if(broadcast_enabled!=broadcast_enabled_)++broadcast_epoch_;
    broadcast_enabled_=broadcast_enabled;broadcast_music_=broadcast_music;
}
void AudioEngine::start(const std::string& capture,const std::string& render,bool monitor,const std::string& broadcast){
    if(capture.empty()||render.empty()||capture.size()>4096||render.size()>4096)throw std::runtime_error("Select a microphone and an output endpoint.");
    if(broadcast.size()>4096)throw std::runtime_error("Invalid broadcast endpoint identifier.");
    if(!broadcast.empty()){
        if(broadcast==render)throw std::runtime_error("Monitor output and broadcast output must be different endpoints.");
        const auto devices=enumerate_devices();bool found=false;
        for(const auto& device:devices)if(device["id"]==broadcast&&device["direction"]=="render"){
            found=true;
            if(device.value("virtual_peer_id",std::string())==capture)throw std::runtime_error("The selected input would feed the virtual microphone back into itself.");
        }
        if(!found)throw std::runtime_error("The selected broadcast output is unavailable.");
    }else if(broadcast_enabled_)throw std::runtime_error("Select a virtual microphone feed before enabling broadcast.");
    if(state_==1||state_==2)throw std::runtime_error("Stop the current session before changing devices.");
    stop();stop_=false;monitor_=monitor;frames_=0;underruns_=0;overflows_=0;discontinuities_=0;queued_=0;drift_ppm_=0;processing_peak_us_=0;algorithm_latency_=-1;
    {std::lock_guard guard(details_);error_.clear();capture_id_=capture;render_id_=render;}
    broadcast_id_=broadcast;broadcast_state_=0;broadcast_peak_=0;broadcast_underruns_=0;broadcast_overflows_=0;++broadcast_epoch_;
    state_=1;worker_=std::thread(&AudioEngine::run,this,capture,render,broadcast);
}
void AudioEngine::stop(){
    stop_=true;if(worker_.joinable())worker_.join();state_=0;input_peak_=voice_peak_=output_peak_=0;queued_=0;music_playing_=false;broadcast_state_=0;broadcast_peak_=0;
}
void AudioEngine::load_music(const std::string& path){
    if(state_==1||state_==2)throw std::runtime_error("Stop audio before replacing the accompaniment.");
    stop();auto decoded=read_wave(path);music_=std::move(decoded);music_position_=0;music_restart_=false;
    {std::lock_guard guard(details_);music_path_=path;}
}
void AudioEngine::music_transport(bool playing,bool loop){
    if(playing&&music_.empty())throw std::runtime_error("Load a WAV accompaniment first.");
    if(playing&&music_position_.load()>=music_.size()/2.0/48000)music_restart_=true;
    music_loop_=loop;music_playing_=playing;
}
Json AudioEngine::status()const{
    const auto p=parameters();std::lock_guard guard(details_);
    constexpr std::array<const char*,4> states{"stopped","preparing","running","faulted"};
    return {{"protocol_version",1},{"version","0.3.0"},{"state",states.at(state_.load())},{"error",error_},
        {"capture_id",capture_id_},{"render_id",render_id_},{"sample_rate",48000},{"channels",2},
        {"parameters",{{"gain_db",p.gain_db},{"warmth_db",p.warmth_db},{"presence_db",p.presence_db},{"air_db",p.air_db},{"reverb",p.reverb},{"music_db",p.music_db},{"muted",p.muted},{"highpass",p.highpass},{"compressor",p.compressor},{"robot",p.robot},{"monitor",monitor_.load()},{"music_loop",music_loop_.load()},{"noise_suppression",p.noise_suppression},{"noise_suppress_db",p.noise_suppress_db},{"pitch_enabled",p.pitch_enabled},{"pitch_semitones",p.pitch_semitones},{"formant_semitones",p.formant_semitones},{"formant_compensation",p.formant_compensation},{"broadcast_enabled",broadcast_enabled_.load()},{"broadcast_music",broadcast_music_.load()}}},
        {"meters",{{"input_db",level_db(input_peak_)},{"voice_db",level_db(voice_peak_)},{"output_db",level_db(output_peak_)},{"broadcast_db",level_db(broadcast_peak_)}}},
        {"metrics",{{"processed_frames",frames_.load()},{"underrun_frames",underruns_.load()},{"overflow_events",overflows_.load()},{"discontinuities",discontinuities_.load()},{"queued_frames",queued_.load()},{"capture_buffer_frames",capture_buffer_.load()},{"render_buffer_frames",render_buffer_.load()},{"drift_correction_ppm",drift_ppm_.load()},{"algorithm_latency_samples",algorithm_latency_.load()},{"processing_peak_us",processing_peak_us_.load()}}},
        {"music",{{"path",music_path_},{"duration_seconds",music_.size()/2.0/48000},{"position_seconds",music_position_.load()},{"playing",music_playing_.load()},{"loop",music_loop_.load()}}},
        {"broadcast",{{"render_id",broadcast_id_},{"state",states.at(broadcast_state_.load())},{"underrun_frames",broadcast_underruns_.load()},{"overflow_frames",broadcast_overflows_.load()}}},
        {"effect_buffers",{{"noise_samples",VoiceChain::noise_buffer_samples},{"pitch_samples",VoiceChain::pitch_buffer_samples},{"combined_samples",VoiceChain::combined_buffer_samples}}},
        {"capabilities",{{"physical_audio",true},{"wav_mix",true},{"equalizer",true},{"compressor",true},{"reverb",true},{"robot",true},{"virtual_driver",false},{"broadcast_routing",true},{"noise_suppression",true},{"rnnoise",false},{"pitch_shift",true},{"formant_shift",true},{"neural_voice",false}}}};
}
void AudioEngine::run(std::string capture,std::string render,std::string broadcast)noexcept{
    try{
        ComScope com;ComPtr<IMMDeviceEnumerator> enumerator;check(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&enumerator)),"Cannot initialize audio devices");
        Client in,out;capture_buffer_=in.initialize(enumerator.Get(),capture,true);const UINT32 output_capacity=out.initialize(enumerator.Get(),render,false);render_buffer_=output_capacity;
        ComPtr<IAudioCaptureClient> reader;check(in.audio->GetService(IID_PPV_ARGS(&reader)),"Cannot obtain capture service");
        ComPtr<IAudioRenderClient> writer;check(out.audio->GetService(IID_PPV_ARGS(&writer)),"Cannot obtain render service");
        DriftBuffer queue;VoiceChain processor(parameters());algorithm_latency_=processor.latency_samples();
        std::unique_ptr<BroadcastSink> sender;
        if(!broadcast.empty())sender=std::make_unique<BroadcastSink>(broadcast,broadcast_enabled_,muted_,broadcast_music_,broadcast_state_,broadcast_peak_,broadcast_underruns_,broadcast_epoch_);
        RealtimeScope realtime;
        BYTE* initial=nullptr;check(writer->GetBuffer(output_capacity,&initial),"Cannot prime output");check(writer->ReleaseBuffer(output_capacity,AUDCLNT_BUFFERFLAGS_SILENT),"Cannot release initial output");
        in.start();out.start();state_=2;bool primed=false;std::size_t music_frame=static_cast<std::size_t>(music_position_*48000);
        const HANDLE events[]{in.event.value,out.event.value};
        while(!stop_){
            if(broadcast_state_==3)throw std::runtime_error("Virtual microphone feed failed. Stop audio, check the selected endpoint, and try again.");
            const DWORD wait=WaitForMultipleObjects(2,events,FALSE,50);
            if(wait==WAIT_FAILED)throw std::runtime_error("Audio event wait failed.");
            UINT32 packet=0;check(reader->GetNextPacketSize(&packet),"Capture endpoint was disconnected");
            float input_peak=0;
            while(packet){
                BYTE* bytes=nullptr;UINT32 count=0;DWORD flags=0;
                check(reader->GetBuffer(&bytes,&count,&flags,nullptr,nullptr),"Cannot read capture packet");
                if(flags&AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY){++discontinuities_;queue.clear();primed=false;processor.reset();++broadcast_epoch_;}
                const auto* values=reinterpret_cast<const float*>(bytes);
                for(UINT32 i=0;i<count;++i){float value=(flags&AUDCLNT_BUFFERFLAGS_SILENT)?0:values[i];if(!std::isfinite(value))value=0;input_peak=std::max(input_peak,std::abs(value));queue.push(value);}
                check(reader->ReleaseBuffer(count),"Cannot release capture packet");check(reader->GetNextPacketSize(&packet),"Cannot read next packet");
            }
            if(input_peak>0)input_peak_=std::max(input_peak,input_peak_.load()*0.88f);else input_peak_=input_peak_.load()*0.94f;
            UINT32 padding=0;check(out.audio->GetCurrentPadding(&padding),"Output endpoint was disconnected");
            const UINT32 available=output_capacity-padding;
            if(!available)continue;
            const auto processing_start=std::chrono::steady_clock::now();
            BYTE* bytes=nullptr;check(writer->GetBuffer(available,&bytes),"Cannot obtain output packet");
            auto* samples=reinterpret_cast<float*>(bytes);const auto p=parameters();processor.configure(p);
            if(!primed&&queue.size()>=DriftBuffer::target)primed=true;
            const double correction=std::clamp((static_cast<double>(queue.size())-DriftBuffer::target)/DriftBuffer::target*0.001,-0.003,0.003);
            drift_ppm_=static_cast<float>(correction*1000000);float voice_peak=0,output_peak=0;
            if(music_restart_.exchange(false))music_frame=0;
            const bool listen=monitor_;const float music_gain=db_gain(p.music_db);const bool play_music=music_playing_;const bool loop=music_loop_;
            const auto broadcast_time=GetTickCount64();
            for(UINT32 i=0;i<available;++i){
                float voice=primed?processor.process(queue.pop(1+correction)):0;
                voice_peak=std::max(voice_peak,std::abs(voice));float left=0,right=0;
                if(play_music&&!music_.empty()){
                    if(music_frame>=music_.size()/2){if(loop)music_frame=0;else music_playing_=false;}
                    if(music_frame<music_.size()/2){left=music_[music_frame*2]*music_gain;right=music_[music_frame*2+1]*music_gain;++music_frame;}
                }
                if(sender&&!sender->push({voice,left,right,broadcast_time,broadcast_epoch_.load()}))++broadcast_overflows_;
                left=std::clamp(voice+left,-ceiling,ceiling);right=std::clamp(voice+right,-ceiling,ceiling);
                samples[i*2]=listen?left:0;samples[i*2+1]=listen?right:0;output_peak=std::max({output_peak,std::abs(samples[i*2]),std::abs(samples[i*2+1])});
            }
            check(writer->ReleaseBuffer(available,0),"Cannot submit output packet");
            const double elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-processing_start).count();
            processing_peak_us_=std::max(processing_peak_us_.load(),elapsed);
            frames_+=available;queued_=static_cast<unsigned>(queue.size());underruns_=queue.underruns;overflows_=queue.overflows;music_position_=music_frame/48000.0;voice_peak_=std::max(voice_peak,voice_peak_.load()*0.85f);output_peak_=std::max(output_peak,output_peak_.load()*0.85f);
            if(queue.size()<2){primed=false;processor.reset();++broadcast_epoch_;}
        }
    }catch(const std::exception& e){std::lock_guard guard(details_);error_=e.what();state_=3;broadcast_enabled_=false;input_peak_=voice_peak_=output_peak_=0;monitor_=false;muted_=true;music_playing_=false;}
    catch(...){std::lock_guard guard(details_);error_="Unknown audio failure.";state_=3;broadcast_enabled_=false;monitor_=false;muted_=true;music_playing_=false;}
}
} // namespace resonvella
