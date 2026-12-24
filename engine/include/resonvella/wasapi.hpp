#pragma once
#include "dsp.hpp"
#include <json.hpp>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace resonvella {
using Json = nlohmann::json;
Json enumerate_devices();

class AudioEngine {
    std::thread worker_;
    std::atomic<bool> stop_{false};
    std::atomic<int> state_{0}; // 0 stopped, 1 preparing, 2 running, 3 faulted
    std::atomic<float> gain_{0},warmth_{1.5f},presence_{2},air_{1},reverb_{0.12f},music_db_{-12};
    std::atomic<float> noise_db_{-18},pitch_semitones_{0},formant_semitones_{0};
    std::atomic<bool> noise_suppression_{false},pitch_enabled_{false},formant_compensation_{true};
    std::atomic<bool> muted_{true},highpass_{true},compressor_{true},robot_{false};
    std::atomic<float> input_peak_{0},voice_peak_{0},output_peak_{0};
    std::atomic<std::uint64_t> frames_{0},underruns_{0},overflows_{0},discontinuities_{0};
    std::atomic<unsigned> queued_{0},capture_buffer_{0},render_buffer_{0};
    std::atomic<float> drift_ppm_{0};
    std::atomic<int> algorithm_latency_{-1};
    std::atomic<double> processing_peak_us_{0};
    std::atomic<double> music_position_{0};
    std::atomic<bool> music_playing_{false},music_loop_{true},monitor_{false};
    std::atomic<bool> music_restart_{false};
    std::atomic<bool> broadcast_enabled_{false},broadcast_music_{false};
    std::atomic<int> broadcast_state_{0};
    std::atomic<float> broadcast_peak_{0};
    std::atomic<std::uint64_t> broadcast_underruns_{0},broadcast_overflows_{0},broadcast_epoch_{1};
    std::string broadcast_id_;
    mutable std::mutex details_;
    std::string error_,capture_id_,render_id_,music_path_;
    std::vector<float> music_; // Stereo, immutable while a session is running.
    void run(std::string capture, std::string render,std::string broadcast) noexcept;
public:
    ~AudioEngine();
    Parameters parameters() const noexcept;
    void update_parameters(const Json& input);
    void start(const std::string& capture,const std::string& render,bool monitor,const std::string& broadcast="");
    void stop();
    void load_music(const std::string& path);
    void music_transport(bool playing,bool loop);
    Json status() const;
};
} // namespace resonvella
