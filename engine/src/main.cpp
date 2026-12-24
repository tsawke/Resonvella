#include "resonvella/wasapi.hpp"
#include "resonvella/wave.hpp"
#include "resonvella/voice_chain.hpp"
#include <iostream>
#include <string>

int main(int argc,char** argv){
    using namespace resonvella;
    try{
        if(argc>4&&std::string(argv[1])=="--render-effects"){
            std::ifstream config(utf8_path(argv[4]));if(!config)throw std::runtime_error("Cannot read effect parameters.");
            Json settings;config>>settings;AudioEngine validator;validator.update_parameters(settings);
            auto p=validator.parameters();p.muted=false;VoiceChain processor(p);
            auto input=read_wave(argv[2]);const auto frames=input.size()/2;
            std::vector<float> output(frames+processor.latency_samples());float peak=0;
            for(std::size_t i=0;i<output.size();++i){const float value=i<frames?(input[i*2]+input[i*2+1])*0.5f:0;output[i]=processor.process(value);peak=std::max(peak,std::abs(output[i]));}
            write_wave(utf8_path(argv[3]),output);std::cout<<Json{{"input_frames",frames},{"output_frames",output.size()},{"algorithm_latency_samples",processor.latency_samples()},{"peak_dbfs",level_db(peak)}}.dump()<<'\n';return 0;
        }
        if(argc>1&&std::string(argv[1])=="--devices"){std::cout<<enumerate_devices().dump()<<'\n';return 0;}
        if(argc>2&&std::string(argv[1])=="--render-demo"){
            VoiceProcessor processor;Parameters p;p.muted=false;processor.configure(p);std::vector<float> signal(48000*3);
            for(std::size_t i=0;i<signal.size();++i){float t=static_cast<float>(i)/48000;float input=t<2?0.15f*(std::sin(t*2*std::numbers::pi_v<float>*220)+0.4f*std::sin(t*2*std::numbers::pi_v<float>*440)):0;signal[i]=processor.process(input);}
            write_wave(utf8_path(argv[2]),signal);std::cout<<"Synthetic DSP test WAV written.\n";return 0;
        }
        if(argc<2||std::string(argv[1])!="--serve"){std::cerr<<"Resonvella engine 0.2.0\n  --devices\n  --serve (JSON Lines over stdin/stdout)\n  --render-demo <output.wav>\n  --render-effects <input.wav> <output.wav> <parameters.json>\n";return 0;}
        AudioEngine engine;std::string line;
        while(std::getline(std::cin,line)){
            Json id=nullptr;bool quit=false;
            try{
                if(line.size()>65536)throw std::runtime_error("Control message exceeds 64 KiB.");
                const auto request=Json::parse(line);id=request.value("id",Json(nullptr));
                const auto method=request.at("method").get<std::string>();const auto params=request.value("params",Json::object());Json result;
                if(method=="devices")result=enumerate_devices();
                else if(method=="status")result=engine.status();
                else if(method=="parameters"){engine.update_parameters(params);result=engine.status();}
                else if(method=="start"){engine.start(params.at("capture_id").get<std::string>(),params.at("render_id").get<std::string>(),params.value("monitor",false),params.value("broadcast_id",std::string()));result=engine.status();}
                else if(method=="stop"){engine.stop();result=engine.status();}
                else if(method=="load_music"){engine.load_music(params.at("path").get<std::string>());result=engine.status();}
                else if(method=="music_transport"){engine.music_transport(params.at("playing").get<bool>(),params.value("loop",true));result=engine.status();}
                else if(method=="shutdown"){engine.stop();result={{"stopped",true}};quit=true;}
                else throw std::runtime_error("Unknown engine method.");
                std::cout<<Json{{"id",id},{"ok",true},{"result",result}}.dump()<<std::endl;
            }catch(const std::exception& e){std::cout<<Json{{"id",id},{"ok",false},{"error",e.what()}}.dump()<<std::endl;}
            if(quit)break;
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
