module;
// Dependencies
#define IMGUI_DEFINE_MATH_OPERATORS
#include <imgui_internal.h>
#include <Input_Lite.h>
#include <subprocess.h>

// C++ standard
#include <thread>
#include <chrono>

module test.utils;

import utils;
import interact;

using namespace std::chrono_literals;

/*
Wait rule:
- Busy loop: 1ms
- Gui wait: 20ms (longer than 1 frame)
//*/

namespace TestUtils
{
    std::string run_command(std::vector<const char*> _cmd, int* _exit_code)
    {
        Utils::debug_printf("Begin subprocess");
        if (NULL != _cmd.back()) { _cmd.push_back(NULL); }
        subprocess_s process;
        // _cmd.push_back(nullptr);
        int options = 0;
        options |= subprocess_option_combined_stdout_stderr;
        options |= subprocess_option_inherit_environment;
        // NULL environment + inherit flag to inherit environment from parent proc
        int rc = subprocess_create_ex(_cmd.data(), options, NULL, &process);
        if (0 != rc) { return std::format("Failed to create subproc ({}), {}", rc, strerror(errno)); }
        FILE* out = subprocess_stdout(&process);
        if (!out) {
            Utils::debug_printf("Stdout pipe not enabled");
            subprocess_join(&process, _exit_code);
            subprocess_destroy(&process);
            return "Failed to read stdout";
        }
        std::string result;
        char buffer[256];
        while (true) {
            Utils::debug_printf("Reading subprocess output");
            if (!fgets(buffer, sizeof(buffer), out))
                break;
            result += buffer;
        }
        int process_return;
        subprocess_join(&process, &process_return);
        subprocess_destroy(&process);
        Utils::debug_printf("Finished subprocess");
        return result;
    }

    bool ParseRect(std::string const &_str, ImRect &_rect)
    {
        int x, y, w, h;
        std::istringstream iss(_str);
        if (!(iss >> x >> y >> w >> h)) { return false; } // Failed to parse string
        if ((0 > x) || (0 > y) || (0 > w) || (0 > h)) { return false; } // Invalid values
        _rect = ImRect((float)x, (float)y, (float)(x + w), (float)(y + h));
        return true;
    }

    ImRect get_win_rect()
    {
        const std::vector<const char*> cmd = {"/usr/bin/env", "bash", "./winpos.sh", "AlphaBuild"};
        ImRect rect{0, 0, 0, 0};
        while (!ParseRect(run_command(cmd), rect)) {
            Utils::debug_printf("Failed to parse command output to rect");
            std::this_thread::sleep_for(1ms);
        }
        Utils::debug_printf("Window rect: (%f, %f, %f, %f)", rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
        return rect;
    }

    void left_click_widget(std::size_t const &_menu, std::size_t _repeat)
    {
        static ImRect win_rect = get_win_rect();
        // Limited loop until the menu rect is found in interactives
        while ((0 < _repeat) && (!Interactives::_get_singleton().contains(_menu))) {
            std::this_thread::sleep_for(1ms);
            _repeat--;
        }
        ImRect widget_rect = Interactives::_get_singleton()[_menu];
        Utils::debug_printf("Widget relative rect: (%f, %f, %f, %f)", widget_rect.Min.x, widget_rect.Min.y, widget_rect.Max.x, widget_rect.Max.y);
        // Calculate the absolute widget position relative to screen size
        ImVec2 widget_pos{win_rect.Min + ((widget_rect.Min + widget_rect.Max) / 2)};
        Utils::debug_printf("Widget absolute pos: (%f, %f)", widget_pos.x, widget_pos.y);
        // Move mouse
        SL::Input_Lite::SendInput(SL::Input_Lite::MousePositionAbsoluteEvent{0, 0});
        std::this_thread::sleep_for(20ms);
        SL::Input_Lite::SendInput(SL::Input_Lite::MousePositionAbsoluteEvent{(int)widget_pos.x, (int)widget_pos.y});
        // Left click
        std::this_thread::sleep_for(20ms);
        Utils::debug_printf("Left clicking");
        SL::Input_Lite::SendInput(SL::Input_Lite::MouseButtonEvent{true, SL::Input_Lite::MouseButtons::LEFT});
        SL::Input_Lite::SendInput(SL::Input_Lite::MouseButtonEvent{false, SL::Input_Lite::MouseButtons::LEFT});
        std::this_thread::sleep_for(20ms);
    }
}

