module;
// Dependencies
#include <volk.h>
#include <VkBootstrap.h>
#include <glm/glm.hpp>
#include <backends/imgui_impl_vulkan.h>

// C++ standard
#include <vector>

export module vk.context;

// import vulkan;

export struct Vertex
{
    glm::vec3 position;
    glm::vec3 color;
};

export class VkContext {
public:

    // Default constructor zero-initializes members nicely
    VkContext() = default;
    ~VkContext() = default;

    // Optional: Delete copy constructor/assignment to avoid accidental copies
    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;
};