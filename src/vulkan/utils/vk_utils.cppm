module;
// Dependencies
#include <volk.h>

// C++ standard
#include <vector>
#include <string>

export module vk.utils;

export namespace VkUtils{
    const std::string vk_to_string(VkResult result);
    void check_vk_result(VkResult result);
}