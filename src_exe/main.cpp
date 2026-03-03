// C++ standard
#include <filesystem>

import app;
import utils;

int main(int argc, char** argv)
{
    // Change process's current dir to exe's dir
    Utils::set_process_name("ALPHA BUILD");
    std::filesystem::path exe_path = Utils::get_exe_dir();
    std::filesystem::current_path(exe_path);
    if (!App::_get_singleton()._init())
        return -1;
    App::_get_singleton()._loop();
    App::_get_singleton()._deinit();

    return 0;
}
