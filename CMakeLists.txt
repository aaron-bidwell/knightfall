cmake_minimum_required(VERSION 3.25)
project(Knightfall LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(MSVC)
    add_compile_options(/W4 /permissive- /Zc:preprocessor)
endif()

# --- Third-party: ozz-animation via FetchContent (not in this vcpkg registry) ---
include(FetchContent)

set(ozz_build_fuse OFF CACHE BOOL "" FORCE)
set(ozz_build_tools OFF CACHE BOOL "" FORCE)
set(ozz_build_samples OFF CACHE BOOL "" FORCE)
set(ozz_build_howtos OFF CACHE BOOL "" FORCE)
set(ozz_build_tests OFF CACHE BOOL "" FORCE)
set(ozz_build_gltf OFF CACHE BOOL "" FORCE)
set(ozz_build_data OFF CACHE BOOL "" FORCE)
set(ozz_build_msvc_rt_dll ON CACHE BOOL "" FORCE)  # vcpkg triplet is dynamic CRT (/MD); ozz must match

FetchContent_Declare(
    ozz-animation
    GIT_REPOSITORY https://github.com/guillaumeblanc/ozz-animation.git
    GIT_TAG        0.16.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(ozz-animation)

set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)  # disable Luau CLI (not needed for this project)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)  # disable Luau tests (not needed for this project)

FetchContent_Declare(
    luau
    GIT_REPOSITORY https://github.com/luau-lang/luau.git
    GIT_TAG 0.742
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(luau)

add_subdirectory(Engine)
add_subdirectory(Game)
