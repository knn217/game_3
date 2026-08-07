module;
// Dependencies
#include <volk.h>
#include <vk_mem_alloc_raii.hpp>

// C++ standard
#include <vector>
#include <string>

export module vk.utils;

export namespace VkUtils{
    const std::string vk_to_string(VkResult result);
    void check_vk_result(VkResult result);
    // Use value() for vk::raii functions that can return different types depending on define
    template<class T> T vk_hpp(T&& t) { return std::forward<T>(t); }
    template<class T> T vk_hpp(vk::ResultValue<T>&& t) { return std::forward<T>(t.value); }
#ifdef VULKAN_HPP_EXPECTED
    template<class T> T vk_hpp(VULKAN_HPP_EXPECTED<T, vk::Result>&& t) { return std::forward<T>(t.value()); }
#endif
}