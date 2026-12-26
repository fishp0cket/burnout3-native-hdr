#pragma once
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace b3gfx::hdr {
inline bool enabled(const char* value) { return value && !std::strcmp(value, "1"); }

inline int nits(const char* value, int lo, int hi) {
    if (!value) return 0;
    const auto* end = value + std::strlen(value);
    int result = 0;
    const auto r = std::from_chars(value, end, result);
    return r.ec == std::errc() && r.ptr == end && result >= lo && result <= hi ? result : 0;
}

struct Settings {
    bool requested = false, check = false;
    int white = 0, peak = 0;

    static Settings environment() {
        return {enabled(std::getenv("B3_HDR")), enabled(std::getenv("B3_HDR_CHECK")),
                nits(std::getenv("B3_HDR_WHITE"), 80, 400), nits(std::getenv("B3_HDR_PEAK"), 100, 10000)};
    }
};

struct Levels {
    float white = 0, peak = 0;
    bool valid() const { return peak > white && white > 0; }
};

// SDL reports Windows' SDR white in scRGB units and headroom relative
// to that white. Compute the peak before applying the paper-white override.
inline Levels levels(const Settings& options, float sdr_white, float headroom) {
    if (!std::isfinite(sdr_white) || !std::isfinite(headroom) || sdr_white <= 0 || headroom <= 1) return {};
    const float reported = sdr_white * headroom;
    if (!std::isfinite(reported) || reported <= 1) return {};
    const float max_peak = std::min(reported, 10000.0f / 80.0f);
    const float peak = options.peak ? std::min(max_peak, options.peak / 80.0f) : max_peak;
    const float white = options.white ? options.white / 80.0f : sdr_white;
    return white < peak ? Levels{white, peak} : Levels{};
}
}  // namespace b3gfx::hdr
