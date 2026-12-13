#include "Knightfall/Core/Application.h"
#include "Knightfall/Renderer/Renderer.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <spdlog/spdlog.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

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

    float rotationDegrees = 0.0f;
    const float rotationSpeed = 45.0f;
    const float offsetX = 0.0;

    bool pickupActive = true;
    int score = 0;

    const glm::vec3 pickupPosition(offsetX, 0.0f, 0.0f);
    const float pickupRadius = 0.8f;

    const float floorTop = -0.5f;
    const float floorHalfSize = 5.0f;
    const float eyeHeight = 1.7f;
    const float standingEyeY = floorTop + eyeHeight;

    const glm::vec3 spawnPosition(2.0f, standingEyeY, -3.0f);
    glm::vec3 cameraPosition = spawnPosition;


    float verticalVelocity = 0.0f;
    bool grounded = true;

    const float gravity = -9.8f;
    const float jumpSpeed = 5.0f;
    const float cameraSpeed = 2.0f;

    const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    
    const glm::vec3 initialForward = glm::normalize(-cameraPosition);

    float yawDegrees = glm::degrees(
        std::atan2(initialForward.x, initialForward.z)
    );

    float pitchDegrees = glm::degrees(
        std::asin(initialForward.y)
    );

    const float mouseSensitivity = 0.12f;

    if (!SDL_SetWindowRelativeMouseMode(m_impl->window, true))
    {
        spdlog::error("Could not enable mouse look: {}", SDL_GetError());
        return 1;
    }

    while (running) {
        const glm::vec3 playerCenter = cameraPosition - glm::vec3(0.0f, eyeHeight * 0.5f, 0.0f);

        if (pickupActive && glm::distance(playerCenter, pickupPosition) <= pickupRadius) {
            pickupActive = false;
            ++score;

            spdlog::info("Collected! Score: {}", score);
            SDL_SetWindowTitle(
                m_impl->window,
                "Knightfall you win press R to restart"
            );  
        }

        const Uint64 currentTimestamp = SDL_GetTicksNS();
        const double deltaTime = static_cast<double>(currentTimestamp - previousTimestamp) / 1000000000.0;

        previousTimestamp = currentTimestamp;

        const float dt = static_cast<float>(std::min(deltaTime, 0.05));

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
                    if (event.key.key == SDLK_SPACE && !event.key.repeat && grounded) {
                        verticalVelocity = jumpSpeed;
                        grounded = false;
                    }
                    if (event.key.scancode == SDL_SCANCODE_R && !event.key.repeat) {
                        pickupActive = true;
                        score = 0;

                        cameraPosition = spawnPosition;
                        verticalVelocity = 0.0f;
                        grounded = true;
                        rotationDegrees = 0.0f;

                        yawDegrees = glm::degrees(
                            std::atan2(initialForward.x, initialForward.z)
                        );
                        pitchDegrees = glm::degrees(
                            std::asin(initialForward.y)
                        );

                        SDL_SetWindowTitle(m_impl->window, "Knightfall");
                    }
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    yawDegrees += event.motion.xrel * mouseSensitivity;
                    pitchDegrees -= event.motion.yrel * mouseSensitivity;

                    yawDegrees = std::fmod(yawDegrees, 360.0f);
                    pitchDegrees = std::clamp(pitchDegrees, -89.0f, 89.0f);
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


        const float yawRadians = glm::radians(yawDegrees);
        const float pitchRadians = glm::radians(pitchDegrees);

        const glm::vec3 cameraForward(
            std::sin(yawRadians) * std::cos(pitchRadians),
            std::sin(pitchRadians),
            std::cos(yawRadians) * std::cos(pitchRadians)
        );

        const glm::vec3 cameraRight = glm::normalize(glm::cross(worldUp, cameraForward));

        const glm::vec3 walkForward(
            std::sin(yawRadians),
            0.0f,
            std::cos(yawRadians)
        );

        const bool* keys = SDL_GetKeyboardState(nullptr);

        glm::vec3 moveDirection(0.0f);

        if (keys[SDL_SCANCODE_W]) moveDirection += walkForward;
        if (keys[SDL_SCANCODE_S]) moveDirection -= walkForward;

        if (keys[SDL_SCANCODE_A]) moveDirection -= cameraRight;
        if (keys[SDL_SCANCODE_D]) moveDirection += cameraRight;

        if (glm::length(moveDirection) > 0.0f) {
            cameraPosition += glm::normalize(moveDirection) * cameraSpeed * dt;
        }

        const float previousEyeY = cameraPosition.y;

        verticalVelocity += gravity * dt;
        cameraPosition.y += verticalVelocity * dt;

        rotationDegrees += rotationSpeed * static_cast<float>(deltaTime);
        rotationDegrees = std::fmod(rotationDegrees, 360.0f);


        const bool overFloor = std::abs(cameraPosition.x) <= floorHalfSize &&
        std::abs(cameraPosition.z) <= floorHalfSize;

        grounded = false;

        if (overFloor && verticalVelocity <= 0.0f && previousEyeY >= standingEyeY && cameraPosition.y <= standingEyeY) {
            cameraPosition.y = standingEyeY;
            verticalVelocity = 0.0f;
            grounded = true;
        }

        if (cameraPosition.y < -10.0f) {
            cameraPosition = spawnPosition;
            verticalVelocity = 0.0f;
            grounded = true;
        }

        const glm::mat4 view = glm::lookAtLH(
            cameraPosition,
            cameraPosition + cameraForward,
            worldUp
        );

        m_impl->renderer->RenderFrame(offsetX, rotationDegrees, view, pickupActive);
    }

    SDL_SetWindowRelativeMouseMode(m_impl->window, false);
    return 0;
}

}
