// Driver-independent checks for the actual transfer functions from the shader.
// Compile with c++ -std=c++20 -Isrc tests/test_hdr.cpp -o test_hdr
#include "b3gfx/hdr/settings.h"
#include "b3gfx/hdr/transfer.h"
#include <cstdio>
#include <limits>

using namespace b3gfx::hdr;
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "line %d failed: %s\n", __LINE__, #test); return 1; } } while (0)
int main() {
    CHECK(!enabled(nullptr) && !enabled("10") && !enabled("0") && enabled("1"));
    CHECK(nits(nullptr, 80, 400) == 0 && nits("80", 80, 400) == 80);
    for (auto* s : {"", "abc", "100x", " 123", "-80", "401", "79", "99999999999"})
        CHECK(nits(s, 80, 400) == 0);
    const float inf = std::numeric_limits<float>::infinity();
    CHECK(!levels({}, 2, 1).valid() && !levels({}, 0, 3).valid());
    CHECK(!levels({}, inf, 2).valid() && !levels({}, 1, std::nanf("")).valid());
    auto panel = levels({}, 2.5f, 3);
    CHECK(panel.white == 2.5f && panel.peak == 7.5f);
    auto manual = levels({true, false, 160, 1000}, 2.5f, 3);
    CHECK(manual.white == 2 && manual.peak == 7.5f);
    CHECK(levels({true, false, 160, 480}, 2.5f, 3).peak == 6);
    CHECK(!levels({true, false, 200, 150}, 2.5f, 3).valid());

    CHECK(decode_channel(-1) == 0 && decode_channel(0) == 0);
    CHECK(std::fabs(decode_channel(0.5f) - 0.21404114f) < 1e-6f);
    CHECK(decode_channel(1) == 1 && std::isfinite(decode_channel(inf)));
    int samples = 0;
    for (float headroom : {1.01f, 1.5f, 2.0f, 3.0f, 5.0f, 12.5f}) {
        auto l = levels({}, 2.5f, headroom);
        float last = 0;
        for (int i = 0; i <= 65536; ++i) {
            float y = decode_channel(i / 4096.0f);
            float result = y * highlight_gain(y, l.white, l.peak);
            CHECK(std::isfinite(result) && result >= 0);
            CHECK(result >= last - 1e-5f && result <= l.peak + 1e-5f);
            if (i <= 4096) CHECK(result == y * l.white);
            else CHECK(result > l.white);
            last = result;
            ++samples;
        }
    }
    std::printf("HDR tests passed, %d ramp samples. Neutral values for a 200/600 nit display:\n", samples);
    for (float v : {0.0f, 0.5f, 1.0f, 1.25f, 1.5f, 255.0f/128.0f, 4.0f}) {
        float y = decode_channel(v);
        std::printf("%.3f -> %.2f nits\n", v, 80.0f * y * highlight_gain(y, panel.white, panel.peak));
    }
}
