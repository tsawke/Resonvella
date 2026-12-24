#pragma once
#include "dsp.hpp"
#include <atomic>

namespace resonvella {
struct BroadcastFrame {float voice=0,music_left=0,music_right=0;std::uint64_t time_ms=0,epoch=0;};
class BroadcastQueue {
    std::array<BroadcastFrame,4096> frames_{};
    alignas(64) std::atomic<std::uint64_t> write_{0};
    alignas(64) std::atomic<std::uint64_t> read_{0};
public:
    bool push(const BroadcastFrame& frame) noexcept {
        const auto write=write_.load(std::memory_order_relaxed),read=read_.load(std::memory_order_acquire);
        if(write-read>=frames_.size())return false;
        frames_[write%frames_.size()]=frame;write_.store(write+1,std::memory_order_release);return true;
    }
    bool pop(BroadcastFrame& frame) noexcept {
        const auto read=read_.load(std::memory_order_relaxed),write=write_.load(std::memory_order_acquire);
        if(read==write)return false;
        frame=frames_[read%frames_.size()];read_.store(read+1,std::memory_order_release);return true;
    }
    std::size_t size()const noexcept {
        const auto read=read_.load(std::memory_order_acquire),write=write_.load(std::memory_order_acquire);
        return static_cast<std::size_t>(write-read);
    }
};
inline std::array<float,2> broadcast_sample(const BroadcastFrame& frame,bool enabled,bool muted,bool include_music,std::uint64_t now,std::uint64_t epoch) noexcept {
    if(!enabled||frame.epoch!=epoch||now<frame.time_ms||now-frame.time_ms>100)return {};
    const float voice=muted?0:frame.voice;
    return {std::clamp(voice+(include_music?frame.music_left:0),-ceiling,ceiling),std::clamp(voice+(include_music?frame.music_right:0),-ceiling,ceiling)};
}
}
