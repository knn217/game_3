module;
// C++ standard
#include <thread>

export module test.app;

import singleton;

export class TestApp : public Singleton<TestApp>{
public:
    void _init_app();
    void _deinit_app();
protected:
    void _app_full();
    std::thread _app_thread;
    std::mutex _mutex;
    std::condition_variable _con_var;
    bool _unlocked = false;
};
