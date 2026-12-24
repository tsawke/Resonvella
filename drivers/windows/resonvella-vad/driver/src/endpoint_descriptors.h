#pragma once
#include "common.h"

enum RESONVELLA_WAVE_PIN : ULONG {
    ResonvellaWavePinSystem = 0,
    ResonvellaWavePinBridge = 1,
};

enum RESONVELLA_TOPOLOGY_PIN : ULONG {
    ResonvellaTopologyPinWave = 0,
    ResonvellaTopologyPinEndpoint = 1,
};

extern PCFILTER_DESCRIPTOR g_ResonvellaRenderWaveFilter;
extern PCFILTER_DESCRIPTOR g_ResonvellaCaptureWaveFilter;
extern PCFILTER_DESCRIPTOR g_ResonvellaRenderTopologyFilter;
extern PCFILTER_DESCRIPTOR g_ResonvellaCaptureTopologyFilter;
