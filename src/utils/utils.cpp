module;
//  Dependencies
#include <tiny_gltf_v3.h>

// C++ standard
#include <filesystem>
#include <charconv>
#include <cstdarg>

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
    void debug_printf(const char* fmt, ...)
    {
#ifndef NDEBUG
        std::printf("[DEBUG] ");
        va_list args;
        va_start(args, fmt);
        std::vprintf(fmt, args);
        va_end(args);
        std::printf("\n");
#else
        (void)fmt; // avoid unused warning
#endif
    }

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

    void set_process_name(const char* name)
    {
#if defined(_WIN32) || defined(_WIN64)
        // Windows: Sets the title of the console window
        SetConsoleTitleA(name);
#elif defined(__linux__)
        // Linux: Sets the process name (max 16 chars)
        prctl(PR_SET_NAME, name, 0, 0, 0);
#elif defined(__APPLE__)
        // macOS: Sets the thread name for the main thread
        pthread_setname_np(name);
#endif
    }

    bool create_parent_path(std::filesystem::path const &file_path)
    {
        if (!file_path.has_parent_path()) { return true; }
        std::error_code ec;
        std::filesystem::create_directories(file_path.parent_path(), ec);
        if (ec){
            Utils::debug_printf("Failed to create directory(%s) with error code(%s)\n", file_path.string().c_str(), ec.message().c_str());
            return false;
        }
        return true;
    }

    FilesVec list_dir_files(std::string const &_dir)
    {
        FilesVec result{};
        for (const auto& _entry : std::filesystem::directory_iterator(_dir)) {
            if (_entry.is_regular_file()) {
                result.push_back(_entry.path());
            }
        }
        return result;
    }

    int stoi_or_zero(std::string const &_string)
    {
        int value = 0;
        auto result = std::from_chars(_string.data(), _string.data() + _string.size(), value);
        if (std::errc() != result.ec) { return 0; }
        return value;
    }


    std::uint8_t extract_bits(std::uint16_t number, std::uint8_t size, std::uint8_t pos)
    {
        return (((1 << size) - 1) & (number >> pos));
    }

    bool load_model(tg3_model &_model, const char *_filename) {
        tg3_parse_options opts;
        tg3_error_stack errors;
        tg3_parse_options_init(&opts);
        tg3_error_stack_init(&errors);
        tg3_error_code err = tg3_parse_file(&_model, &errors, _filename, 10, &opts);
        if (TG3_OK != err) {
            for (uint32_t i = 0; i < errors.count; i++) {
                fprintf(stderr, "[%d] %s\n", (int)errors.entries[i].severity,
                        errors.entries[i].message ? errors.entries[i].message : "(null)");
            }
        }
        // ... use model ...
        // tg3_model_free(&_model);
        // tg3_error_stack_free(&errors);
        return true;
    }
}

std::size_t get_next_type_id()
{
    static std::size_t last_id = 0;
    return last_id++;
}