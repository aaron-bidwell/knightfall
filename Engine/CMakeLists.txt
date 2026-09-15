find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

add_library(Engine STATIC
    src/Core/Application.cpp
)

add_library(Knightfall::Engine ALIAS Engine)

target_include_directories(Engine PUBLIC include)

target_link_libraries(Engine
    PUBLIC
        SDL3::SDL3
        glm::glm
        spdlog::spdlog
)
