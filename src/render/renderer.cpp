module;
// Local headers

// Shaders
#include <bind_vert.hlsl>
#include <bind_frag.hlsl>

// Dependencies
#include <SDL3/SDL.h>

// C++ standard
#include <cmath>
#include <cstdint>

module renderer;

import utils;
import render.utils;
import world;

#define SHADER_PATH             "./resources/shaders_compiled/"
#define VERT_PATH               SHADER_PATH "RawTriangle.vert.hlsl.spv"
#define FRAG_PATH               SHADER_PATH "SolidColor.frag.hlsl.spv"

static World3d world{};
static auto vertices = world.build_vertices();
int vert_size = vertices.size();
int buff_size = vert_size * sizeof(World3d::Vertex);

Renderer::Renderer(){}
Renderer::~Renderer(){}

bool Renderer::_init(SDL_Window* window, SDL_GPUDevice* gpu_device)
{
    this->_window = window;
    this->_gpu_device = gpu_device;
    if (!this->_window) {
        Utils::debug_printf("_init(): Invalid SDL window");
        return false;
    }
    if (!this->_gpu_device) {
        Utils::debug_printf("_init(): Invalid SDL GPU device");
        return false;
    }
    return true;
}

void Renderer::_deinit()
{
    this->_release();
}

void Renderer::_setup()
{
    if (this->_ready) { return; }
    SDL_WaitForGPUIdle(this->_gpu_device); // Make sure it's safe to setup
    this->_create_buffers();
    this->_upload_storage_buffers();
    if (!this->_create_pipeline()) {
        Utils::debug_printf("_init(): Failed to create pipeline");
        return;
    }
    this->_ready = true;
}

void Renderer::_release()
{
    if (!this->_ready) { return; }
    this->_ready = false;
    SDL_WaitForGPUIdle(this->_gpu_device); // Make sure it's safe to release
    SDL_ReleaseGPUGraphicsPipeline(this->_gpu_device, this->_pipeline);
    SDL_ReleaseGPUBuffer(this->_gpu_device, this->_shader_buffer);
    SDL_ReleaseGPUBuffer(this->_gpu_device, this->_color_data_buffer);
    SDL_ReleaseGPUTransferBuffer(this->_gpu_device, this->_transfer_buffer);
}

void Renderer::_create_buffers()
{
    // Create a GPU buffer for vertices (GPU friendly)
    SDL_GPUBufferCreateInfo buf_info{};
    buf_info.size = buff_size;
    buf_info.usage = SDL_GPU_BUFFERUSAGE_VERTEX; // any readable usage is fine
    this->_shader_buffer = SDL_CreateGPUBuffer(this->_gpu_device, &buf_info);

    // Create transfer buffer for transport (for transport between CPU and GPU)
    SDL_GPUTransferBufferCreateInfo transfer_info{};
    transfer_info.size = buff_size; // Buffer size should be the max usage, currently, current max usage is sending the initial color data
    this->_transfer_buffer = SDL_CreateGPUTransferBuffer(this->_gpu_device, &transfer_info);
}

void Renderer::_upload_storage_buffers()
{
    // Initial =================================================================
    // Upload color array to GPU storage buffer(for later use)
    {
        HLSLPP_Color colors[3] = {
            hlslpp::float4{1.0f, 0.0f, 0.0f, 1.0f}, // red
            hlslpp::float4{0.0f, 1.0f, 0.0f, 1.0f}, // green
            hlslpp::float4{0.0f, 0.0f, 1.0f, 1.0f}, // blue
        };
        SDL_GPUBufferCreateInfo info = {
            .usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ,
            .size = sizeof(colors)
        };
        this->_color_data_buffer = SDL_CreateGPUBuffer(this->_gpu_device, &info);
        void* ptr = SDL_MapGPUTransferBuffer(this->_gpu_device, this->_transfer_buffer, true);
        memcpy(ptr, colors, sizeof(colors));
        SDL_UnmapGPUTransferBuffer(this->_gpu_device, this->_transfer_buffer);
        // copy transfer → GPU buffer
        {
            SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(this->_gpu_device);
            SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(command_buffer);
            
            SDL_GPUTransferBufferLocation src{};
            src.transfer_buffer = this->_transfer_buffer;
            src.offset = 0;
            
            SDL_GPUBufferRegion dst{};
            dst.buffer = this->_color_data_buffer;
            dst.offset = 0;
            dst.size = sizeof(colors);
            
            SDL_UploadToGPUBuffer(copy_pass, &src, &dst, true);
            
            SDL_EndGPUCopyPass(copy_pass);
            SDL_SubmitGPUCommandBuffer(command_buffer);
        }
    }
}

bool Renderer::_create_pipeline()
{
    // Load shaders (Need to specify the number of storage, uniform buffers,...)
    SDL_GPUShader* vert_shader = RenderUtils::LoadShader(SDL_GPU_SHADERSTAGE_VERTEX,
        this->_gpu_device, VERT_PATH, 0, 1, 1, 0);
    if (vert_shader == nullptr) { return false; }
    SDL_GPUShader* frag_shader = RenderUtils::LoadShader(SDL_GPU_SHADERSTAGE_FRAGMENT,
        this->_gpu_device, FRAG_PATH, 0, 1, 0, 0);
    if (frag_shader == nullptr) { return false; }

    // Persistent pipeline =================================================================
    // Create pipeline for sending vertex data
    SDL_GPUColorTargetDescription color_desc = {};
    color_desc.format = SDL_GetGPUSwapchainTextureFormat(this->_gpu_device, this->_window);
    SDL_GPUGraphicsPipelineCreateInfo pipeline_info = {};
    pipeline_info.target_info.num_color_targets = 1;
    pipeline_info.target_info.color_target_descriptions = &color_desc;
    // pipeline_info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipeline_info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_LINE;
    pipeline_info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_FRONT;
    pipeline_info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    pipeline_info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    SDL_GPUVertexBufferDescription vert_desc[]{
        {
            .slot = 0,
            .pitch = sizeof(HLSLPP_Vertex), // Size of each vert data
            .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
            .instance_step_rate = 0
        }
    };
    SDL_GPUVertexAttribute vert_attrs[] = {
        {
            .location = 0,
            .buffer_slot = 0,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
            .offset = 0
        }, {
            .location = 1,
            .buffer_slot = 0,
            .format = SDL_GPU_VERTEXELEMENTFORMAT_UINT,
            .offset = sizeof(float) * 3
        }
    };
    SDL_GPUVertexInputState vert_input{};
    vert_input.num_vertex_buffers = 1;
    vert_input.vertex_buffer_descriptions = vert_desc;
    vert_input.num_vertex_attributes = 2;
    vert_input.vertex_attributes = vert_attrs;
    pipeline_info.vertex_input_state = vert_input;
    pipeline_info.vertex_shader = vert_shader;
    pipeline_info.fragment_shader = frag_shader;

    this->_pipeline = SDL_CreateGPUGraphicsPipeline(this->_gpu_device, &pipeline_info);
    if (this->_pipeline == nullptr)
    {
        Utils::debug_printf("Error: SDL_CreateGPUGraphicsPipeline(): %s", SDL_GetError());
        return false;
    }

    // cleanup
    SDL_ReleaseGPUShader(this->_gpu_device, vert_shader);
    SDL_ReleaseGPUShader(this->_gpu_device, frag_shader);

    return true;
}

void Renderer::_render(SDL_GPUCommandBuffer* _command_buffer, SDL_GPUTexture* _swapchain_texture)
{
    if (!this->_ready) { return; }
    // Create a render pass for pipeline
    if (_swapchain_texture != nullptr) {
        // 1st, push uniform buffer to vert and frag shader, SDL gpu separate them into different space
        {
            static float t = 0;
            t += 0.01;
            // Camera rotation
            float s = sin(t);
            float c = cos(t);
            // ==============================================================================================
            HLSLPP_UniformBuffer_b0_vert uniform_data_b0_vert{};
            uniform_data_b0_vert._view_offset = hlslpp::float3(10.0f, -6.0f, 4.0f * s);
            // Camera view projection
            uniform_data_b0_vert._view_projection = hlslpp::float4x4{
                1, 0, 0, 3.5f,
                0, 1, 0, -6.5f,
                0, 0, 1, 9.5f,
                0, 0, 1, 9.5f
            };
            SDL_PushGPUVertexUniformData(_command_buffer, 0, &uniform_data_b0_vert, sizeof(uniform_data_b0_vert));
            // ==============================================================================================
            HLSLPP_UniformBuffer_b0_frag uniform_data_b0_frag{};
            uniform_data_b0_frag._resolution = hlslpp::float2{1920, 1080};
            // Camera Position
            uniform_data_b0_frag._camera_pos = hlslpp::float3(0.0f, 2.0f * sin(t * 2.7f), -12.0f);
            // Camera rotate XZ
            uniform_data_b0_frag._camera_pos = hlslpp::float3(
                uniform_data_b0_frag._camera_pos.x * c - uniform_data_b0_frag._camera_pos.z * s,
                uniform_data_b0_frag._camera_pos.y,
                uniform_data_b0_frag._camera_pos.x * s + uniform_data_b0_frag._camera_pos.z * c
            );
            // Camera dir
            uniform_data_b0_frag._camera_dir = hlslpp::float3(
                0.0f * c - 0.8f * s,
                0.0f,
                0.0f * s + 0.8f * c
            );
            // Camera Plane U
            uniform_data_b0_frag._camera_right = hlslpp::float3(
                1.0f * c - 0.0f * s,
                0.0f,
                1.0f * s + 0.0f * c
            );
            // Camera Plane V
            float aspect = 1080.0f / 1920.0f;
            uniform_data_b0_frag._camera_up = hlslpp::float3(0.0f, 1.0f * aspect, 0.0f);
            // (no XZ rotation needed since it's pure Y axis)
            SDL_PushGPUFragmentUniformData(_command_buffer, 0, &uniform_data_b0_frag, sizeof(uniform_data_b0_frag));
        }

        this->_transfer(_command_buffer);
        SDL_GPUColorTargetInfo target_info = { 0 };
        target_info.texture = _swapchain_texture;
        target_info.clear_color = (SDL_FColor){ 0.0f, 0.0f, 0.0f, 1.0f };
        target_info.load_op = SDL_GPU_LOADOP_CLEAR;
        target_info.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(_command_buffer, &target_info, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(render_pass, this->_pipeline);

        // bind storage buffer for vert shader
        SDL_GPUBuffer* storage_buffers[] = { this->_color_data_buffer };
        SDL_BindGPUVertexStorageBuffers(render_pass, 0, storage_buffers, 1);
        // SDL_BindGPUFragmentStorageBuffers(render_pass, 0, storage_buffers, 1);

        // Bind the vertex buffer for this pass
        SDL_GPUBufferBinding buffer_binding{};
        buffer_binding.buffer = this->_shader_buffer;
        buffer_binding.offset = 0;
        SDL_BindGPUVertexBuffers(render_pass, 0, &buffer_binding, 1);

        // Draw 3 verts, each vert has 6 floats for data in the buffer
        SDL_DrawGPUPrimitives(render_pass, vert_size, 1, 0, 0);
        SDL_EndGPURenderPass(render_pass);
    }
}

void Renderer::_transfer(SDL_GPUCommandBuffer* _command_buffer)
{
    // Upload CPU vert data (pos + color)
    static float time = 0.0f;
    time += 0.01f;

    // Utils::debug_printf("Size of hlslpp float 3: (%d)", sizeof(hlslpp::float3));
    void* ptr = SDL_MapGPUTransferBuffer(this->_gpu_device, this->_transfer_buffer, true);
    // int buff_size = vertices.size() * sizeof(float) * 3;
    // Utils::debug_printf("Size of buffer: (%d)", buff_size);
    memcpy(ptr, vertices.data(), buff_size);
    SDL_UnmapGPUTransferBuffer(this->_gpu_device, this->_transfer_buffer);

    SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(_command_buffer);

    SDL_GPUTransferBufferLocation src{};
    src.transfer_buffer = this->_transfer_buffer;
    src.offset = 0;

    SDL_GPUBufferRegion dst{};
    dst.buffer = this->_shader_buffer;
    dst.offset = 0;
    dst.size = buff_size;

    SDL_UploadToGPUBuffer(copy_pass, &src, &dst, true);

    SDL_EndGPUCopyPass(copy_pass);
}