#pragma once
#include <guiddef.h>
#include <stdint.h>
DEFINE_GUID(KSPROPSETID_ResonvellaVad,0x2d23d583,0x12ea,0x53b1,0xab,0x1a,0xbe,0x91,0x9a,0xcf,0xd7,0x48);
enum RESONVELLA_VAD_PROPERTY:uint32_t{
    ResonvellaVadPropertyStats=1,ResonvellaVadPropertyResetStats=2,
    ResonvellaVadPropertyVersion=3,ResonvellaVadPropertyLatencyMode=4,
};
enum RESONVELLA_VAD_LATENCY_MODE:uint32_t{
    ResonvellaVadLatencyUltraLow=0,ResonvellaVadLatencyBalanced=1,
    ResonvellaVadLatencyResilient=2,
};
static constexpr uint32_t RESONVELLA_VAD_STATS_VERSION=2;
static constexpr uint32_t RESONVELLA_VAD_DRIVER_ABI=3;
struct RESONVELLA_VAD_STATS_V2{
    uint32_t size,version;
    uint64_t write_frames,read_frames,dropped_frames,silent_frames,discarded_frames;
    uint64_t discontinuities,prime_silence_frames,fade_frames_generated,stale_trim_events;
    uint32_t fill_frames,capacity_frames,high_watermark_frames,low_watermark_frames;
    uint32_t generation,epoch,render_streams,capture_streams,render_state,capture_state;
    uint32_t primed,producer_active,consumer_active,latency_mode,last_reset_reason;
    uint32_t reserved[11];
};
struct RESONVELLA_VAD_VERSION_V1{
    uint32_t size,abi;uint16_t major,minor,patch,build;wchar_t name[64];
};
struct RESONVELLA_VAD_LATENCY_CONFIG_V1{
    uint32_t size,version,mode,reserved;
};
