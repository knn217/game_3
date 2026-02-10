module;

// C++ standard
#include <filesystem>

export module utils;

namespace Utils{
    export std::filesystem::path get_exe_dir();
}