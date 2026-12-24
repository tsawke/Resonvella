// Test utility: virtual capture endpoint statistics only. No audio is written to disk.
#include <Windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <initguid.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <json.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>
using Microsoft::WRL::ComPtr;
using Json=nlohmann::json;
void check(HRESULT result,const char* message){if(FAILED(result))throw std::runtime_error(std::string(message)+" HRESULT="+std::to_string(static_cast<unsigned long>(result)));}
std::wstring wide(const char* text){const int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,nullptr,0);if(count<=1)throw std::runtime_error("Invalid capture ID");std::wstring result(count,L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text,-1,result.data(),count);result.pop_back();return result;}
int main(int argc,char** argv){
    bool initialized=false,started=false;HANDLE event=nullptr;ComPtr<IAudioClient> audio;
    int exit_code=0;
    try{
        if(argc!=3)throw std::runtime_error("Usage: resonvella-capture-probe <virtual-capture-id> <seconds 1..120>");
        const int seconds=std::stoi(argv[2]);if(seconds<1||seconds>120)throw std::runtime_error("Duration outside 1..120 seconds");
        check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),"COM initialization");initialized=true;
        ComPtr<IMMDeviceEnumerator> enumerator;check(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&enumerator)),"Enumerator");
        ComPtr<IMMDevice> device;check(enumerator->GetDevice(wide(argv[1]).c_str(),&device),"Capture endpoint");
        ComPtr<IMMEndpoint> endpoint;check(device.As(&endpoint),"Endpoint direction");EDataFlow direction;check(endpoint->GetDataFlow(&direction),"Data flow");if(direction!=eCapture)throw std::runtime_error("A recording endpoint is required");
        ComPtr<IPropertyStore> properties;check(device->OpenPropertyStore(STGM_READ,&properties),"Properties");PROPVARIANT value;PropVariantInit(&value);check(properties->GetValue(PKEY_Device_FriendlyName,&value),"Name");
        const std::wstring name=value.vt==VT_LPWSTR?value.pwszVal:L"";PropVariantClear(&value);
        if(!name.starts_with(L"CABLE Output")&&!name.starts_with(L"Resonvella Microphone"))throw std::runtime_error("Probe accepts known virtual microphone names only");
        check(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(audio.GetAddressOf())),"Activate");
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;format.nChannels=2;format.nSamplesPerSec=48000;format.wBitsPerSample=32;format.nBlockAlign=8;format.nAvgBytesPerSec=384000;
        check(audio->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY|AUDCLNT_STREAMFLAGS_NOPERSIST,200000,0,&format,nullptr),"Capture initialize");
        event=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!event)throw std::runtime_error("Event creation failed");check(audio->SetEventHandle(event),"Capture event");
        ComPtr<IAudioCaptureClient> reader;check(audio->GetService(IID_PPV_ARGS(&reader)),"Capture reader");check(audio->Start(),"Capture start");started=true;
        std::cout<<Json({{"ready",true},{"sample_rate",48000},{"channels",2},{"audio_saved",false}}).dump()<<std::endl;
        const auto began=GetTickCount64();std::uint64_t frames=0,window_frames=0,discontinuities=0;double square=0,sine=0,cosine=0;float peak=0;
        while(GetTickCount64()-began<static_cast<std::uint64_t>(seconds)*1000){
            const auto waited=WaitForSingleObject(event,100);if(waited==WAIT_TIMEOUT)continue;if(waited!=WAIT_OBJECT_0)throw std::runtime_error("Capture wait failed");
            UINT32 available=0;check(reader->GetNextPacketSize(&available),"Packet size");
            while(available){
                BYTE* data=nullptr;UINT32 count=0;DWORD flags=0;check(reader->GetBuffer(&data,&count,&flags,nullptr,nullptr),"Capture buffer");if(flags&AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY)++discontinuities;
                const auto* samples=reinterpret_cast<const float*>(data);
                for(UINT32 i=0;i<count;++i){const float left=flags&AUDCLNT_BUFFERFLAGS_SILENT?0:samples[i*2];const float right=flags&AUDCLNT_BUFFERFLAGS_SILENT?0:samples[i*2+1];const double sample=(left+right)*.5;peak=std::max({peak,std::abs(left),std::abs(right)});square+=(left*left+right*right)*.5;const double phase=2*std::numbers::pi*440*static_cast<double>(frames)/48000;sine+=sample*std::sin(phase);cosine+=sample*std::cos(phase);++frames;++window_frames;}
                check(reader->ReleaseBuffer(count),"Release capture buffer");check(reader->GetNextPacketSize(&available),"Next packet");
            }
            if(window_frames>=24000){std::cout<<Json({{"elapsed_ms",GetTickCount64()-began},{"frames",frames},{"window_frames",window_frames},{"rms",std::sqrt(square/static_cast<double>(window_frames))},{"peak",peak},{"amplitude_440hz",2*std::hypot(sine,cosine)/static_cast<double>(window_frames)},{"discontinuities",discontinuities}}).dump()<<std::endl;window_frames=0;square=sine=cosine=0;peak=0;}
        }
    }catch(const std::exception& error){std::cout<<Json({{"error",error.what()}}).dump()<<std::endl;exit_code=1;}
    if(started)audio->Stop();audio.Reset();if(event)CloseHandle(event);if(initialized)CoUninitialize();return exit_code;
}
