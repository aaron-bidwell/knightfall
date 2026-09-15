#include "Knightfall/Core/Application.h"
#include "Knightfall/Renderer/Renderer.h"

#include <SDL3/SDL.h>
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

        m_impl->renderer->RenderFrame();
    }

    return 0;
}

}
