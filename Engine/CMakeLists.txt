find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(Jolt CONFIG REQUIRED)

add_library(Engine STATIC
    src/Core/Application.cpp
)

add_library(Knightfall::Engine ALIAS Engine)

target_include_directories(Engine PUBLIC include)

# Match SDL_GPU's LH / [0,1] depth convention across every TU.
target_compile_definitions(Engine PUBLIC
    GLM_FORCE_DEPTH_ZERO_TO_ONE
    GLM_FORCE_LEFT_HANDED
)

target_link_libraries(Engine
    PUBLIC
        SDL3::SDL3
        glm::glm
        spdlog::spdlog
    PRIVATE
        Jolt::Jolt
        ozz_animation
        ozz_base
)
