#pragma once

#include <memory>
#include <glm/mat4x4.hpp>

struct SDL_Window;

namespace kf {

class Renderer {
public:
    explicit Renderer(SDL_Window* window);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    bool IsValid() const;
    void RenderFrame(float offsetX, float rotationDegrees, const glm::mat4& view, bool showCube);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

}
