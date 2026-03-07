module;
// C++ standard
#include <thread>
#include <filesystem>

module test.app;

import app;
import utils;
import event.manager;
import event.app;

void TestApp::_init_app()
{
    this->_app_thread = std::thread([this]{ this->_app_full(); });
    std::unique_lock<std::mutex> lock(this->_mutex);
    Utils::debug_printf("Waiting until app is initialized ...");
    this->_con_var.wait(lock, [this]{ return this->_unlocked; }); // Waits until app is initialized
    Utils::debug_printf("Unlocked");
    this->_unlocked = false;
}
void TestApp::_deinit_app()
{
    EventManager::_get_singleton().trigger(Event::Exit{}); // Trigger app exit event
    Utils::debug_printf("Waiting until app is deinitialized ...");
    this->_app_thread.join();
}
void TestApp::_app_full()
{
    // Change process's current dir to exe's dir
    Utils::set_process_name("ALPHA TEST");
    std::filesystem::path exe_path = Utils::get_exe_dir();
    std::filesystem::current_path(exe_path);
    if (!App::_get_singleton()._init("x11")) // Use x11, wayland doesn't accept input simulation
        { return; }
    Utils::debug_printf("App is initialized");
    this->_unlocked = true; // Mark as unlocked
    this->_con_var.notify_all(); // Wake all waiting threads
    App::_get_singleton()._loop();
    App::_get_singleton()._deinit();
    this->_unlocked = true; // Mark as unlocked
    this->_con_var.notify_all(); // Wake all waiting threads
}