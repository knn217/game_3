// Dependencies
#include <gtest/gtest.h>

// C++ standard
#include <thread>
#include <chrono>

import test.app;
import test.utils;
import gui;

using namespace std::chrono_literals;

void click_menu(std::size_t const &_menu)
{
    TestUtils::left_click_widget(_menu);
    std::this_thread::sleep_for(20ms);
    if (e_ntry__gui_back == _menu) { return; }
    if (e_ntry__gui_disconnect == _menu) { return; }
    EXPECT_EQ(_menu, Gui::_get_singleton()._get_current_menu());
}

TEST(GuiMenu, Traversal)
{
    TestApp::_get_singleton()._init_app();
    //======================================================================================================
    EXPECT_EQ(e_ntry__gui_main, Gui::_get_singleton()._get_current_menu());
    click_menu(e_ntry__gui_start);
    click_menu(e_ntry__gui_back);
    click_menu(e_ntry__gui_online);
    click_menu(e_ntry__gui_back);
    click_menu(e_ntry__gui_settings);
    click_menu(e_ntry__gui_back);
    //======================================================================================================
    TestApp::_get_singleton()._deinit_app();
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
