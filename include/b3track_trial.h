#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace b3track_trial {
constexpr std::uint32_t base = 65u << 20;  // above both More Rivals shadows
constexpr std::uint32_t slot = 640u << 10;
constexpr std::uint32_t end = base + 19u * slot;
inline bool enabled() {
    static const bool on = [] {
        const char* s = std::getenv("B3_TRACK_640");
        return s && std::strcmp(s, "1") == 0;
    }();
    return on;
}
inline bool header(std::uint32_t a) {
    return a >= base && a < end && (a - base) % slot == 0;
}
}
