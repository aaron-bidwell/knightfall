#include "Knightfall/Core/Application.h"

#include <SDL3/SDL.h>
#include <spdlog/spdlog.h>

namespace kf {

struct Application::Impl {
    SDL_Window* window = nullptr;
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

    m_impl->initialized = true;
}

Application::~Application()
{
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
    }

    return 0;
}

}
