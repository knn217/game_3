// Dependencies
#include <gtest/gtest.h>

import test.app;

TEST(Scenario1, step1)
{
    TestApp::_get_singleton()._init_app();
    //======================================================================================================
    EXPECT_TRUE(true);
    //======================================================================================================
    TestApp::_get_singleton()._deinit_app();
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
