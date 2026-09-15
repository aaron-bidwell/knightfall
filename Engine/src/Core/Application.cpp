#include "Knightfall/Core/Application.h"

#include <SDL3/SDL.h>
#include <spdlog/spdlog.h>

namespace kf {

struct Application::Impl {
    SDL_Window* window = nullptr;
    SDL_GPUDevice* device = nullptr;
    bool initialized = false;
};

Application::Application()
    : m_impl(std::make_unique<Impl>())
{
    spdlog::info("Knightfall starting");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        spdlog::error("SDL_Init failed: {}", SDL_GetError());
        return;
    }

    m_impl->window = SDL_CreateWindow("Knightfall", 1280, 720, SDL_WINDOW_RESIZABLE);
    if (!m_impl->window) {
        spdlog::error("SDL_CreateWindow failed: {}", SDL_GetError());
        SDL_Quit();
        return;
    }

    m_impl->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, nullptr);
    if (!m_impl->device) {
        spdlog::error("SDL_CreateGPUDevice failed: {}", SDL_GetError());
        SDL_DestroyWindow(m_impl->window);
        SDL_Quit();
        return;
    }

    if (const char* driver = SDL_GetGPUDeviceDriver(m_impl->device)) {
        spdlog::info("SDL_GPU driver: {}", driver);
    }

    if (!SDL_ClaimWindowForGPUDevice(m_impl->device, m_impl->window)) {
        spdlog::error("SDL_ClaimWindowForGPUDevice failed: {}", SDL_GetError());
        SDL_DestroyGPUDevice(m_impl->device);
        SDL_DestroyWindow(m_impl->window);
        SDL_Quit();
        return;
    }

    m_impl->initialized = true;
}

Application::~Application()
{
    if (m_impl->device) {
        SDL_WaitForGPUIdle(m_impl->device);
        if (m_impl->window) {
            SDL_ReleaseWindowFromGPUDevice(m_impl->device, m_impl->window);
        }
        SDL_DestroyGPUDevice(m_impl->device);
    }
    if (m_impl->window) {
        SDL_DestroyWindow(m_impl->window);
    }
    if (m_impl->initialized) {
        SDL_Quit();
    }
    spdlog::info("Knightfall stopped");
}

int Application::Run()
{
    if (!m_impl->initialized) {
        return 1;
    }

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
                    break;
                default:
                    break;
            }
        }

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(m_impl->device);
        if (!cmd) {
            spdlog::error("SDL_AcquireGPUCommandBuffer failed: {}", SDL_GetError());
            continue;
        }

        SDL_GPUTexture* swapchain = nullptr;
        Uint32 sw_w = 0, sw_h = 0;
        // Blocks on vsync — this is also our frame-pacing mechanism.
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, m_impl->window, &swapchain, &sw_w, &sw_h)) {
            spdlog::error("SDL_WaitAndAcquireGPUSwapchainTexture failed: {}", SDL_GetError());
            SDL_SubmitGPUCommandBuffer(cmd);
            continue;
        }

        if (swapchain) {
            SDL_GPUColorTargetInfo color_target{};
            color_target.texture = swapchain;
            color_target.clear_color = SDL_FColor{ 0.05f, 0.08f, 0.10f, 1.0f };
            color_target.load_op = SDL_GPU_LOADOP_CLEAR;
            color_target.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color_target, 1, nullptr);
            SDL_EndGPURenderPass(pass);
        }

        SDL_SubmitGPUCommandBuffer(cmd);
    }

    return 0;
}

}
