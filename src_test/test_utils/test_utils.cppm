module;
// Dependencies
#include <imgui_internal.h>

// C++ standard
#include <vector>

export module test.utils;

export namespace TestUtils 
{
    std::string run_command(std::vector<const char*> _cmd, int* _exit_code = nullptr);
    bool ParseRect(std::string const &_str, ImRect &_rect);
    ImRect get_win_rect();
    void left_click_widget(std::size_t const &_menu, std::size_t _repeat = 10);
}
