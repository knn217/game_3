module;

// C++ standard
#include <filesystem>

export module utils;

using FilesVec = std::vector<std::filesystem::path>;

export namespace Utils{
    void debug_printf(const char* fmt, ...);
    std::filesystem::path get_exe_dir();
    void set_process_name(const char* name);
    bool create_parent_path(std::filesystem::path const &file_path);
    std::uint8_t extract_bits(std::uint16_t number, std::uint8_t size, std::uint8_t pos);
    FilesVec list_dir_files(std::string const &_dir);
}