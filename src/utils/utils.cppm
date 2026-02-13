module;

// C++ standard
#include <filesystem>

export module utils;

export namespace Utils{
    void debug_printf(const char* fmt, ...);
    std::filesystem::path get_exe_dir();
    void set_process_name(const char* name);
    bool create_parent_path(std::filesystem::path const &file_path);
}