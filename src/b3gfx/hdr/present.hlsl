// Windows scRGB alternative to the SDR present pass. Same fullscreen
// triangle, scene texture and brightness factor. No extra render target.
#include "transfer.h"

#ifdef __spirv__
[[vk::combinedImageSampler]]
#endif
Texture2D<float4> scene : register(t0, space2);
#ifdef __spirv__
[[vk::combinedImageSampler]]
#endif
SamplerState sceneSampler : register(s0, space2);

cbuffer Present : register(b0, space3) {
    float4 levels; // x = game brightness, y = white, z = peak, w = show reference bars
};

float4 main(float2 uv : TEXCOORD0) : SV_Target0 {
    float3 rgb = scene.SampleLevel(sceneSampler, uv, 0).rgb * levels.x;
    float3 c = float3(decode_channel(rgb.r), decode_channel(rgb.g), decode_channel(rgb.b));
    c *= highlight_gain(max(max(c.r, c.g), c.b), levels.y, levels.z);

    // Optional five patches near the top centre. They bypass the shoulder
    // so the last patch is exactly the configured peak.
    if (levels.w > 0.5f && uv.y >= 0.05f && uv.y < 0.12f && uv.x >= 0.25f && uv.x < 0.75f) {
        float band = floor((uv.x - 0.25f) * 10.0f);
        float v = band < 1.0f ? 0.0f : lerp(levels.y, levels.z, saturate((band - 1.0f) / 3.0f));
        c = v.xxx;
    }
    return float4(c, 1.0f);
}
