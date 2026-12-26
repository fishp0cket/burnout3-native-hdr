// Simulate display changes and failed driver calls without an HDR desktop.
#include <cstdio>
struct SDL_Window { bool hdr; float white, headroom; };
struct SDL_GPUGraphicsPipeline {};
enum SDL_GPUPresentMode { SDL_GPU_PRESENTMODE_VSYNC, SDL_GPU_PRESENTMODE_MAILBOX };
enum SDL_GPUSwapchainComposition { SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR };
enum SDL_GPUTextureFormat { SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                            SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT, wrong };
constexpr int SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN = 1;
constexpr int SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT = 2;
constexpr int SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT = 3;
struct SDL_GPUDevice {
    bool available = true, failHDR = false, failSDR = false, wrongFormat = false;
    int changes = 0;
    SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
    SDL_GPUTextureFormat fmt = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
};
SDL_Window* SDL_GetWindowProperties(SDL_Window* w) { return w; }
bool SDL_GetBooleanProperty(SDL_Window* w, int, bool) { return w->hdr; }
float SDL_GetFloatProperty(SDL_Window* w, int id, float) { return id == 2 ? w->white : w->headroom; }
bool SDL_WindowSupportsGPUSwapchainComposition(SDL_GPUDevice* d, SDL_Window*, SDL_GPUSwapchainComposition) { return d->available; }
const char* SDL_GetError() { return "(simulated)"; }
bool SDL_SetGPUSwapchainParameters(SDL_GPUDevice* d, SDL_Window*, SDL_GPUSwapchainComposition c, SDL_GPUPresentMode mode) {
    ++d->changes;
    d->mode = mode;
    if (c == SDL_GPU_SWAPCHAINCOMPOSITION_SDR) {
        if (d->failSDR) return false;
        d->fmt = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    } else {
        if (d->failHDR) return false;
        d->fmt = d->wrongFormat ? wrong : SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
    }
    return true;
}
SDL_GPUTextureFormat SDL_GetGPUSwapchainTextureFormat(SDL_GPUDevice* d, SDL_Window*) { return d->fmt; }
#include "b3gfx/hdr/output.h"

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "line %d failed: %s\n", __LINE__, #test); return 1; } } while (0)

int main() {
    SDL_Window w{true, 2.5f, 3};
    SDL_GPUDevice d;
    SDL_GPUGraphicsPipeline pipe;
    b3gfx::hdr::Output o;
    auto fmt = d.fmt;
    int builds = 0;
    bool failPipeline = false;
    auto update = [&](bool ps2 = false) {
        return o.update(&d, &w, ps2, fmt, [&]() { ++builds; return failPipeline ? nullptr : &pipe; });
    };
    CHECK(update() && !o.active && !d.changes);
    o.mode = SDL_GPU_PRESENTMODE_MAILBOX;
    o.options = {true, true, 0, 0};
    w.hdr = false;
    CHECK(update() && !o.active && !builds);
    w.hdr = true;
    d.available = false;
    CHECK(update() && !o.active && !builds);
    d.available = true;
    CHECK(update(true) && !o.active && !builds);
    failPipeline = true;
    CHECK(update() && !o.active && !d.changes);
    failPipeline = false;
    CHECK(update(true) && update() && o.active && builds == 2 && d.changes == 1);
    CHECK(o.pipeline == &pipe && o.composition() == SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR);
    CHECK(fmt == SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT && d.mode == SDL_GPU_PRESENTMODE_MAILBOX);
    CHECK(update() && o.active && d.changes == 1);
    w.headroom = 2;
    CHECK(update() && o.active && o.light.peak == 5 && d.changes == 1);
    float block[8]{};
    o.uniforms(1.9f, block);
    CHECK(block[0] == 1.9f && block[1] == 2.5f && block[2] == 5 && block[3] == 1);
    CHECK(update(true) && !o.active && d.changes == 2 && o.composition() == SDL_GPU_SWAPCHAINCOMPOSITION_SDR);
    CHECK(update() && o.active && builds == 2 && d.changes == 3);
    w.hdr = false;
    CHECK(update() && !o.active && d.changes == 4 && fmt == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);
    w.hdr = true;
    d.wrongFormat = true;
    CHECK(update() && !o.active && d.changes == 6 && fmt == d.fmt);
    CHECK(update() && !o.active && d.changes == 6);
    d.wrongFormat = false;
    d.failHDR = true;
    d.failSDR = true;
    CHECK(update(true) && !update() && !update() && !o.active);
    d.failSDR = false;
    CHECK(update() && !o.active && fmt == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM);
    d.failHDR = false;
    w.headroom = 1;
    CHECK(update() && !o.active);
    w.headroom = 2;
    CHECK(update() && o.active && builds == 2);
    std::puts("HDR display state tests passed.");
}
