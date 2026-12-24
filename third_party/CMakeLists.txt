# Build only the BSD-licensed SpeexDSP preprocessor, its residual-echo dependency
# and bundled KISS FFT. No codec, external FFT backend or model is linked.
set(SPEEX_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/speexdsp")
add_library(resonvella-speex STATIC
  ${SPEEX_ROOT}/libspeexdsp/preprocess.c
  ${SPEEX_ROOT}/libspeexdsp/filterbank.c
  ${SPEEX_ROOT}/libspeexdsp/fftwrap.c
  ${SPEEX_ROOT}/libspeexdsp/kiss_fft.c
  ${SPEEX_ROOT}/libspeexdsp/kiss_fftr.c
  ${SPEEX_ROOT}/libspeexdsp/mdf.c)
target_include_directories(resonvella-speex PUBLIC ${SPEEX_ROOT}/include PRIVATE ${SPEEX_ROOT}/libspeexdsp)
target_compile_definitions(resonvella-speex PRIVATE FLOATING_POINT USE_KISS_FFT EXPORT= _USE_MATH_DEFINES)
set_property(TARGET resonvella-speex PROPERTY C_STANDARD 11)
if(MSVC)
  target_compile_definitions(resonvella-speex PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_compile_options(resonvella-speex PRIVATE /W1 /utf-8)
endif()
add_library(resonvella-stretch INTERFACE)
target_include_directories(resonvella-stretch SYSTEM INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/signalsmith-stretch
  ${CMAKE_CURRENT_SOURCE_DIR}/signalsmith-linear/include)
