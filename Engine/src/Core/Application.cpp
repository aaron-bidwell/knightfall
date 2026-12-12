#include "Knightfall/Core/Application.h"
#include "Knightfall/Renderer/Renderer.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <spdlog/spdlog.h>

namespace kf {

// Member destruction order: reverse of declaration. Renderer must destruct
// before the window (it releases the device's claim on it), so window is
// declared first, renderer second.
struct Application::Impl {
    SDL_Window* window = nullptr;
    std::unique_ptr<Renderer> renderer;
    bool sdl_initialized = false;
    bool ready = false;
};

Application::Application()
    : m_impl(std::make_unique<Impl>())
{
    spdlog::info("Knightfall starting");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        spdlog::error("SDL_Init failed: {}", SDL_GetError());
        return;
    }
    m_impl->sdl_initialized = true;

    m_impl->window = SDL_CreateWindow("Knightfall", 1280, 720, SDL_WINDOW_RESIZABLE);
    if (!m_impl->window) {
        spdlog::error("SDL_CreateWindow failed: {}", SDL_GetError());
        return;
    }

    m_impl->renderer = std::make_unique<Renderer>(m_impl->window);
    if (!m_impl->renderer->IsValid()) {
        spdlog::error("Renderer failed to initialize");
        return;
    }

    m_impl->ready = true;
}

Application::~Application()
{
    // Explicit order: renderer -> window -> SDL_Quit. Destructor ordering of
    // Impl members handles renderer/window; we just need SDL_Quit last.
    m_impl->renderer.reset();
    if (m_impl->window) {
        SDL_DestroyWindow(m_impl->window);
        m_impl->window = nullptr;
    }
    if (m_impl->sdl_initialized) {
        SDL_Quit();
    }
    spdlog::info("Knightfall stopped");
}

int Application::Run()
{
    if (!m_impl->ready) {
        return 1;
    }

    bool running = true;
    SDL_Event event;

    Uint64 previousTimestamp = SDL_GetTicksNS();
    double elapsedSinceLog = 0.0;
    unsigned int frameSinceLog = 0;

    float offsetX = 0.0;
    const float movementSpeed = 0.6f;

    float rotationDegrees = 0.0f;
    const float rotationSpeed = 45.0f;

    while (running) {
        const Uint64 currentTimestamp = SDL_GetTicksNS();
        const double deltaTime = static_cast<double>(currentTimestamp - previousTimestamp) / 1000000000.0;

        previousTimestamp = currentTimestamp;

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

        elapsedSinceLog += deltaTime;
        ++frameSinceLog;

        if (elapsedSinceLog >= 1.0) {
            const double averageFrameMS = (elapsedSinceLog / frameSinceLog) * 1000.0;
            const double fps = frameSinceLog / elapsedSinceLog;

            spdlog::info(
                "Average frame time: {:.2f} ms, FPS: {:.2f}",
                averageFrameMS, fps
            );

            elapsedSinceLog = 0.0;
            frameSinceLog = 0;
        }

        const bool* keys = SDL_GetKeyboardState(nullptr);

        float direction = 0.0f;

        if (keys[SDL_SCANCODE_A]) {
            direction -= 1.0f;
        }

        if (keys[SDL_SCANCODE_D]) {
            direction += 1.0f;
        }

        offsetX += direction * movementSpeed * static_cast<float>(deltaTime);
        offsetX = std::clamp(offsetX, -0.4f, 0.4f);

        rotationDegrees += rotationSpeed * static_cast<float>(deltaTime);
        rotationDegrees = std::fmod(rotationDegrees, 360.0f);

        m_impl->renderer->RenderFrame(offsetX, rotationDegrees);
    }

    return 0;
}

}
