find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(Jolt CONFIG REQUIRED)

add_library(Engine STATIC
    src/Core/Application.cpp
    src/Renderer/Renderer.cpp
    src/Scripting/ScriptRuntime.cpp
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
        Luau.Compiler
        Luau.VM
)

# --- Shader compilation: GLSL -> SPIR-V via glslangValidator from vcpkg ---
find_program(KF_GLSLANG_VALIDATOR glslangValidator REQUIRED)

set(KF_SHADER_OUT_DIR "${CMAKE_BINARY_DIR}/shaders" CACHE INTERNAL "")
file(MAKE_DIRECTORY ${KF_SHADER_OUT_DIR})

# Map each source .glsl -> compiled .spv. Output name drops the .glsl suffix
# (triangle.vert.glsl -> triangle.vert.spv) so the runtime asks for a clean name.
set(KF_SHADER_SOURCES
    shaders/triangle.vert.glsl
    shaders/triangle.frag.glsl
)

set(KF_SHADER_OUTPUTS "")
foreach(SRC ${KF_SHADER_SOURCES})
    # NAME_WE strips the *longest* extension, so triangle.vert.glsl -> triangle
    # (collides across stages). Strip only trailing ".glsl" ourselves.
    get_filename_component(FNAME ${SRC} NAME)
    string(REGEX REPLACE "\\.glsl$" "" STEM ${FNAME})   # triangle.vert
    set(SPV "${KF_SHADER_OUT_DIR}/${STEM}.spv")
    set(SRC_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${SRC}")
    add_custom_command(
        OUTPUT ${SPV}
        COMMAND ${KF_GLSLANG_VALIDATOR} -V ${SRC_ABS} -o ${SPV}
        DEPENDS ${SRC_ABS}
        COMMENT "Compiling shader ${SRC} -> ${STEM}.spv"
        VERBATIM
    )
    list(APPEND KF_SHADER_OUTPUTS ${SPV})
endforeach()

add_custom_target(EngineShaders DEPENDS ${KF_SHADER_OUTPUTS})
add_dependencies(Engine EngineShaders)
