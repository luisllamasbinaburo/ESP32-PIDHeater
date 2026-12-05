// Minimal Arduino API for the PC simulator. Time only moves when main.cpp calls SimAdvance().
#pragma once

#include <cstdint>
#include <cmath>

inline uint32_t g_simMillis = 0;

inline uint32_t millis() { return g_simMillis; }
inline void SimAdvance(uint32_t ms) { g_simMillis += ms; }
