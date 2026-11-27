
#pragma once

#ifdef _MSC_VER
#include <intrin.h>
#define DEBUG_BREAK() __debugbreak()
#elif defined(__GNUC__) || defined(__clang__)
#define DEBUG_BREAK() __builtin_trap()
#else
#include <cstdlib>
#define DEBUG_BREAK() std::abort()
#endif

// ===== Windows =====
#if defined(_WIN32) || defined(_WIN64)

#define PLATFORM_WINDOWS 1
#include <Windows.h>

// ===== Linux =====
#elif defined(__linux__)

#define PLATFORM_LINUX 1
#include <pthread.h>
#include <sched.h>

// ===== macOS =====
#elif defined(__APPLE__)

#define PLATFORM_MACOS 1
#include <pthread.h>

// ===== Unsupported =====
#else

#error "Unsupported platform!"

#endif
