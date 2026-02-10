module;

// C++ standard
#include <filesystem>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <pthread.h>
#elif defined(__linux__)
#include <unistd.h>
#include <sys/prctl.h>
#endif

module utils;

namespace Utils{
    std::filesystem::path get_exe_dir()
    {
#if defined(_WIN32)
        char buffer[MAX_PATH];
        DWORD len = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
        return std::filesystem::path(std::string(buffer, len)).parent_path();
#elif defined(__APPLE__)
        uint32_t size = 0;
        _NSGetExecutablePath(nullptr, &size); // get required size
        std::string buffer(size, '\0');
        _NSGetExecutablePath(buffer.data(), &size);
        return std::filesystem::path(buffer).parent_path();
#elif defined(__linux__)
        char buffer[4096];
        ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer));
        return std::filesystem::path(std::string(buffer, len)).parent_path();
#else
#error Unsupported platform
#endif
    }
}