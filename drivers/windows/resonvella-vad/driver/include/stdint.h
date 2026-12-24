#pragma once
// Kernel-only fixed-width types. Avoid importing the user-mode MSVC CRT headers.
#ifndef _KERNEL_MODE
#error This compatibility header is for the kernel target only.
#endif
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;
