#pragma once
// SDL_GPU is included by the caller. The window starts in SDR. Change
// composition only between frames, before acquiring the next back buffer.
#include "settings.h"
#include <cstdio>

namespace b3gfx::hdr {
struct Output {
    Settings options{};
    Levels light{};
    bool active = false;
    SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
    SDL_GPUGraphicsPipeline* pipeline = nullptr;

    SDL_GPUSwapchainComposition composition() const {
        return active ? SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR : SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
    }

    template <typename MakePipeline>
    bool update(SDL_GPUDevice* dev, SDL_Window* window, bool ps2, SDL_GPUTextureFormat& format, MakePipeline make) {
        if (!options.requested) return true;
        if (restorePending) return restore(dev, window, format);

        const auto props = SDL_GetWindowProperties(window);
        const bool enabled = SDL_GetBooleanProperty(props, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, false);
        const Levels next = levels(options,
            SDL_GetFloatProperty(props, SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT, 1.0f),
            SDL_GetFloatProperty(props, SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT, 1.0f));
        const State want = ps2 ? State::ps2 : !enabled ? State::desktopSDR :
                           !next.valid() ? State::invalidLevels : State::hdr;
        if (want == previous && next.white == light.white && next.peak == light.peak) return true;
        previous = want;
        light = next;

        if (want == State::hdr) {
            if (active) {
                logLevels();
                return true;
            }
            if (!SDL_WindowSupportsGPUSwapchainComposition(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR)) {
                std::fprintf(stderr, "[HDR] SDR fallback. This driver/display combination lacks scRGB. Try D3D12.\n");
                return true;
            }
            if (!pipeline) pipeline = make();
            if (!pipeline) {
                std::fprintf(stderr, "[HDR] SDR fallback. Cannot create the scRGB pipeline. %s\n", SDL_GetError());
                return true;
            }
            if (SDL_SetGPUSwapchainParameters(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR, mode) &&
                SDL_GetGPUSwapchainTextureFormat(dev, window) == SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT) {
                format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
                active = true;
                logLevels();
                return true;
            }
            std::fprintf(stderr, "[HDR] Failed to select FP16 scRGB. Restoring SDR. %s\n", SDL_GetError());
        } else {
            const char* reason = ps2 ? "PS2 output selected" : !enabled ? "Windows HDR off or unavailable" :
                                 "no headroom above paper white";
            std::fprintf(stderr, "[HDR] SDR output (%s).\n", reason);
            if (!active) return true;
        }

        return restore(dev, window, format);
    }

    void uniforms(float brightness, float (&data)[8]) const {
        data[0] = brightness;
        data[1] = light.white;
        data[2] = light.peak;
        data[3] = options.check ? 1.0f : 0.0f;
    }

private:
    enum class State { unknown, desktopSDR, invalidLevels, ps2, hdr };
    State previous = State::unknown;
    bool restorePending = false;
    bool restore(SDL_GPUDevice* dev, SDL_Window* window, SDL_GPUTextureFormat& format) {
        // A failed switch can leave the swapchain in an unknown state.
        // Never submit a frame with an unconfirmed colour space.
        active = false;
        if (!SDL_SetGPUSwapchainParameters(dev, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode) ||
            !isSDR(SDL_GetGPUSwapchainTextureFormat(dev, window))) {
            if (!restorePending) std::fprintf(stderr, "[HDR] Cannot restore the SDR swapchain. %s\n", SDL_GetError());
            restorePending = true;
            return false;
        }
        restorePending = false;
        format = SDL_GetGPUSwapchainTextureFormat(dev, window);
        return true;
    }
    static bool isSDR(SDL_GPUTextureFormat fmt) {
        return fmt == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM || fmt == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    }
    void logLevels() const {
        std::fprintf(stderr, "[HDR] scRGB FP16 active. White %.1f nits, peak %.1f nits%s.\n",
                     light.white * 80, light.peak * 80, options.check ? ", test bars" : "");
    }
};
}  // namespace b3gfx::hdr
