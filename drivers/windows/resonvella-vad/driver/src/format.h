#pragma once
#include "common.h"

NTSTATUS MdFormatFromKs(
    _In_ const KSDATAFORMAT* data_format,
    _Out_ MdPcmFormat* format) noexcept;

bool MdKsFormatSupported(
    _In_ const KSDATAFORMAT* data_format) noexcept;

extern KSDATAFORMAT_WAVEFORMATEXTENSIBLE g_ResonvellaFloatStereo48;
extern KSDATAFORMAT_WAVEFORMATEXTENSIBLE g_ResonvellaPcm16Stereo48;
extern KSDATAFORMAT_WAVEFORMATEXTENSIBLE g_ResonvellaPcm24Stereo48;
extern KSDATAFORMAT_WAVEFORMATEXTENSIBLE g_ResonvellaPcm32Stereo48;
extern KSDATAFORMAT_WAVEFORMATEXTENSIBLE g_ResonvellaPcm16Mono48;

extern const PKSDATAFORMAT g_ResonvellaSupportedFormats[];
extern const ULONG g_ResonvellaSupportedFormatCount;
