module;
// Dependencies
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

module vk.renderer;

import utils;
import world;
import vk.context;
import vk.utils;

static World3d world{};
static auto vertices = world.build_vertices();
int vert_size = vertices.size();
int buff_size = vert_size * sizeof(World3d::Vertex);

VkRenderer::VkRenderer(){}
VkRenderer::~VkRenderer(){}

bool VkRenderer::_init(SDL_Window* _window)
{
    if (!VkUtils::create_instance()) {
        Utils::debug_printf("Failed to create Vulkan instance.");
        return false;
    }
    // Create Window Surface, this surface will be copied into imgui's window data later
    if (!SDL_Vulkan_CreateSurface(_window, VkContext::g_Instance, VkContext::g_Allocator, &VkContext::g_MainWindowData.Surface)) {
        Utils::debug_printf("Failed to create Vulkan surface.");
        return false;
    }
    if (!VkUtils::select_physical_device()) {
        Utils::debug_printf("Failed to select physical device.");
        return false;
    }
    if (!VkUtils::create_logical_device()) {
        Utils::debug_printf("Failed to create logical device.");
        return false;
    }
    if (!VkUtils::get_graphics_queue()) {
        Utils::debug_printf("Failed to get graphics queue.");
        return false;
    }
    if (!VkUtils::setup_vulkan_memory_allocator()) {
        Utils::debug_printf("Failed to setup VMA.");
        return false;
    }
    if (!VkUtils::create_descriptor_pool()) {
        Utils::debug_printf("Failed to create descriptor pool.");
        return false;
    }
    return true;
}

bool VkRenderer::_create_pipeline()
{
    // Init pipeline after gui, since gui initiate the renderpass (for now)
    VkUtils::init_vertex_buffer();
    if (!VkUtils::init_pipeline()) {
        Utils::debug_printf("Failed to init pipeline.");
        return false;
    }

    return true;
}

void VkRenderer::_deinit()
{

}

void VkRenderer::_render()
{

}
