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
    if (!App::_get_singleton()._init("x11", 0)) { return -1; } // uncap FPS
    // if (!App::_get_singleton()._init("x11", 80)) { return -1; } // Use specific FPS
    // if (!App::_get_singleton()._init()) { return -1; } // default to wayland,60 FPS
    App::_get_singleton()._loop();
    App::_get_singleton()._deinit();

    return 0;
}
