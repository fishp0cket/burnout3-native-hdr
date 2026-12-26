// Shared between present.hlsl and tests/test_hdr.cpp. The game's GS colours
// are display-referred. Decode after the brightness multiplier, without the
// SDR clipping step. Bound exceptional scene values before taking powers.
#ifdef __cplusplus
#pragma once
#include <algorithm>
#include <cmath>
namespace b3gfx::hdr {
using std::min;
using std::max;
using std::pow;
using std::exp2;
#endif

static float decode_channel(float code) {
    float v = min(16.0f, max(0.0f, code));
    return v <= 0.04045f ? v / 12.92f : pow((v + 0.055f) / 1.055f, 2.4f);
}

// Input is relative to SDR white. Scale all channels equally in linear
// light to preserve their ratios. Unit slope on both sides of white.
// White and peak are in Windows scRGB units (1.0 = 80 cd/m^2).
static float highlight_gain(float brightest, float white, float peak) {
    if (brightest <= 1.0f) return white;
    float room = max(peak - white, 0.0001f);
    float extra = (brightest - 1.0f) * white;
    float mapped = white + room * (1.0f - exp2(-1.44269504f * extra / room));
    return min(mapped, peak) / brightest;
}

#ifdef __cplusplus
}  // namespace b3gfx::hdr
#endif
