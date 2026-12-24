// Included inside wasapi.cpp's private namespace to share the WASAPI RAII helpers.
class BroadcastSink {
    BroadcastQueue queue_;
    std::atomic<bool> stop_{false};
    std::thread thread_;
public:
    BroadcastSink(const std::string& id,std::atomic<bool>& enabled,std::atomic<bool>& muted,std::atomic<bool>& music,std::atomic<int>& state,std::atomic<float>& peak,std::atomic<std::uint64_t>& underruns,std::atomic<std::uint64_t>& epoch){
        std::promise<void> preparation;auto ready=preparation.get_future();
        thread_=std::thread([&,id,preparation=std::move(preparation)]()mutable{
            bool prepared=false;
            try{
                ComScope scope;ComPtr<IMMDeviceEnumerator> enumerator;check(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&enumerator)),"Cannot create broadcast endpoint enumerator");
                Client output;const auto capacity=output.initialize(enumerator.Get(),id,false);
                ComPtr<IAudioRenderClient> writer;check(output.audio->GetService(IID_PPV_ARGS(&writer)),"Cannot open virtual microphone feed");
                BYTE* initial=nullptr;check(writer->GetBuffer(capacity,&initial),"Cannot prime broadcast output");check(writer->ReleaseBuffer(capacity,AUDCLNT_BUFFERFLAGS_SILENT),"Cannot prime broadcast output");
                RealtimeScope realtime;output.start();state=2;prepared=true;preparation.set_value();
                bool primed=false;double phase=0;BroadcastFrame a{},b{};bool have_a=false,have_b=false;
                while(!stop_){
                    const auto wait=WaitForSingleObject(output.event.value,50);if(wait==WAIT_TIMEOUT)continue;if(wait!=WAIT_OBJECT_0)throw std::runtime_error("Broadcast event wait failed");
                    UINT32 padding=0;check(output.audio->GetCurrentPadding(&padding),"Virtual microphone feed disconnected");const auto available=capacity-padding;if(!available)continue;
                    BYTE* raw=nullptr;check(writer->GetBuffer(available,&raw),"Cannot obtain broadcast buffer");auto* samples=reinterpret_cast<float*>(raw);
                    if(!primed&&queue_.size()>=480)primed=true;
                    const double ratio=1+std::clamp((static_cast<double>(queue_.size())-960)/960*0.001,-0.003,0.003);
                    const auto now=GetTickCount64();float block_peak=0;
                    for(UINT32 i=0;i<available;++i){
                        if(primed&&!have_a)have_a=queue_.pop(a);
                        if(primed&&!have_b)have_b=queue_.pop(b);
                        std::array<float,2> mixed{};
                        if(have_a&&have_b){
                            auto first=broadcast_sample(a,enabled,muted,music,now,epoch);auto second=broadcast_sample(b,enabled,muted,music,now,epoch);
                            for(int c=0;c<2;++c)mixed[c]=std::lerp(first[c],second[c],static_cast<float>(phase));
                            phase+=ratio;
                            while(phase>=1){a=b;have_a=have_b;have_b=queue_.pop(b);phase-=1;if(!have_b){phase=0;break;}}
                        }else{++underruns;primed=false;phase=0;have_a=have_b=false;}
                        samples[i*2]=mixed[0];samples[i*2+1]=mixed[1];block_peak=std::max({block_peak,std::abs(mixed[0]),std::abs(mixed[1])});
                    }
                    check(writer->ReleaseBuffer(available,0),"Cannot send broadcast buffer");peak=block_peak;
                }
                state=0;peak=0;
            }catch(...){state=3;peak=0;enabled=false;if(!prepared)preparation.set_exception(std::current_exception());}
        });
        try{ready.get();}catch(...){stop_=true;if(thread_.joinable())thread_.join();throw;}
    }
    ~BroadcastSink(){stop_=true;if(thread_.joinable())thread_.join();}
    bool push(const BroadcastFrame& frame)noexcept{return queue_.push(frame);}
};
