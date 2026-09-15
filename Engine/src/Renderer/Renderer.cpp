#include "Knightfall/Renderer/Renderer.h"

#include <SDL3/SDL.h>
#include <spdlog/spdlog.h>

#include <filesystem>
#include <fstream>
#include <vector>

namespace kf {

namespace {

std::vector<uint8_t> ReadBinaryFile(const std::filesystem::path& path)
{
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) {
        return {};
    }
    const auto size = f.tellg();
    f.seekg(0);
    std::vector<uint8_t> data(static_cast<size_t>(size));
    f.read(reinterpret_cast<char*>(data.data()), size);
    return data;
}

SDL_GPUShader* LoadSpirvShader(SDL_GPUDevice* device,
                                const std::filesystem::path& spv_path,
                                SDL_GPUShaderStage stage)
{
    const auto bytecode = ReadBinaryFile(spv_path);
    if (bytecode.empty()) {
        spdlog::error("Renderer: SPIR-V file empty or missing: {}", spv_path.string());
        return nullptr;
    }

    SDL_GPUShaderCreateInfo info{};
    info.code = bytecode.data();
    info.code_size = bytecode.size();
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = stage;

    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &info);
    if (!shader) {
        spdlog::error("SDL_CreateGPUShader failed for {}: {}",
                      spv_path.filename().string(), SDL_GetError());
    }
    return shader;
}

std::filesystem::path ShadersDir()
{
    // SDL_GetBasePath returns a string owned by SDL — do not free.
    if (const char* base = SDL_GetBasePath()) {
        return std::filesystem::path{base} / "shaders";
    }
    return "shaders";
}

}

struct Renderer::Impl {
    SDL_Window* window = nullptr;
    SDL_GPUDevice* device = nullptr;
    SDL_GPUGraphicsPipeline* triangle_pipeline = nullptr;
    bool valid = false;
};

Renderer::Renderer(SDL_Window* window)
    : m_impl(std::make_unique<Impl>())
{
    m_impl->window = window;

    m_impl->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, nullptr);
    if (!m_impl->device) {
        spdlog::error("SDL_CreateGPUDevice failed: {}", SDL_GetError());
        return;
    }

    if (const char* driver = SDL_GetGPUDeviceDriver(m_impl->device)) {
        spdlog::info("SDL_GPU driver: {}", driver);
    }

    if (!SDL_ClaimWindowForGPUDevice(m_impl->device, m_impl->window)) {
        spdlog::error("SDL_ClaimWindowForGPUDevice failed: {}", SDL_GetError());
        return;
    }

    const auto shaders_dir = ShadersDir();
    SDL_GPUShader* vs = LoadSpirvShader(m_impl->device,
                                         shaders_dir / "triangle.vert.spv",
                                         SDL_GPU_SHADERSTAGE_VERTEX);
    SDL_GPUShader* fs = LoadSpirvShader(m_impl->device,
                                         shaders_dir / "triangle.frag.spv",
                                         SDL_GPU_SHADERSTAGE_FRAGMENT);
    if (!vs || !fs) {
        if (vs) SDL_ReleaseGPUShader(m_impl->device, vs);
        if (fs) SDL_ReleaseGPUShader(m_impl->device, fs);
        return;
    }

    SDL_GPUColorTargetDescription color_target_desc{};
    color_target_desc.format = SDL_GetGPUSwapchainTextureFormat(m_impl->device, m_impl->window);

    SDL_GPUGraphicsPipelineCreateInfo pipeline_info{};
    pipeline_info.vertex_shader = vs;
    pipeline_info.fragment_shader = fs;
    pipeline_info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipeline_info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipeline_info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipeline_info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    pipeline_info.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    pipeline_info.target_info.num_color_targets = 1;
    pipeline_info.target_info.color_target_descriptions = &color_target_desc;

    m_impl->triangle_pipeline = SDL_CreateGPUGraphicsPipeline(m_impl->device, &pipeline_info);

    SDL_ReleaseGPUShader(m_impl->device, vs);
    SDL_ReleaseGPUShader(m_impl->device, fs);

    if (!m_impl->triangle_pipeline) {
        spdlog::error("SDL_CreateGPUGraphicsPipeline failed: {}", SDL_GetError());
        return;
    }

    m_impl->valid = true;
}

Renderer::~Renderer()
{
    if (m_impl->device) {
        SDL_WaitForGPUIdle(m_impl->device);
        if (m_impl->triangle_pipeline) {
            SDL_ReleaseGPUGraphicsPipeline(m_impl->device, m_impl->triangle_pipeline);
        }
        if (m_impl->window) {
            SDL_ReleaseWindowFromGPUDevice(m_impl->device, m_impl->window);
        }
        SDL_DestroyGPUDevice(m_impl->device);
    }
}

bool Renderer::IsValid() const
{
    return m_impl->valid;
}

void Renderer::RenderFrame()
{
    if (!m_impl->valid) {
        return;
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(m_impl->device);
    if (!cmd) {
        spdlog::error("SDL_AcquireGPUCommandBuffer failed: {}", SDL_GetError());
        return;
    }

    SDL_GPUTexture* swapchain = nullptr;
    Uint32 sw_w = 0, sw_h = 0;
    // Blocks on vsync — also our frame-pacing mechanism.
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, m_impl->window, &swapchain, &sw_w, &sw_h)) {
        spdlog::error("SDL_WaitAndAcquireGPUSwapchainTexture failed: {}", SDL_GetError());
        SDL_SubmitGPUCommandBuffer(cmd);
        return;
    }

    if (swapchain) {
        SDL_GPUColorTargetInfo color_target{};
        color_target.texture = swapchain;
        color_target.clear_color = SDL_FColor{ 0.05f, 0.08f, 0.10f, 1.0f };
        color_target.load_op = SDL_GPU_LOADOP_CLEAR;
        color_target.store_op = SDL_GPU_STOREOP_STORE;

        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color_target, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(pass, m_impl->triangle_pipeline);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    }

    SDL_SubmitGPUCommandBuffer(cmd);
}

}
