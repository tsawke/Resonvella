#include "resonvella/broadcast_queue.hpp"
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace resonvella;
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(){
    try{
        BroadcastFrame frame{0.3f,0.1f,-0.1f,1000,3};
        require(broadcast_sample(frame,false,false,true,1010,3)[0]==0,"disabled send leaked");
        require(broadcast_sample(frame,true,true,false,1010,3)[0]==0,"muted voice leaked");
        require(broadcast_sample(frame,true,true,true,1010,3)[0]==0.1f,"music must be independent of voice mute");
        require(broadcast_sample(frame,true,false,false,1101,3)[0]==0,"stale audio leaked");
        require(broadcast_sample(frame,true,false,false,1010,4)[0]==0,"previous epoch leaked");
        require(broadcast_sample(frame,true,false,false,999,3)[0]==0,"future timestamp accepted");
        require(broadcast_sample(frame,true,false,false,1010,3)[0]==0.3f,"voice send failed");
        frame.voice=2;require(broadcast_sample(frame,true,false,true,1010,3)[0]==ceiling,"send ceiling failed");
        BroadcastQueue queue;constexpr std::uint64_t count=200000;
        std::thread producer([&]{for(std::uint64_t i=0;i<count;++i){BroadcastFrame next{};next.epoch=i;while(!queue.push(next))std::this_thread::yield();}});
        bool ordered=true;
        for(std::uint64_t i=0;i<count;++i){BroadcastFrame next{};while(!queue.pop(next))std::this_thread::yield();if(next.epoch!=i)ordered=false;}
        producer.join();require(ordered,"SPSC ordering failed");require(queue.size()==0,"queue did not drain");
        std::cout<<"PASS: send gates, independent music, age/epoch rejection, ceiling, concurrent SPSC ordering\n";
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
