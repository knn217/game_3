#if 0

#pragma once

// Local headers
#include "input_data.h"

// C++ standard
#include <string>

class MotionHandler
{
public:
    auto getLevel() -> std::uint8_t(&)[4] { return mLevel; }
    auto getTimer() -> std::uint8_t(&)[4] { return mTimer; }

    void receveInput(const std::int8_t &dir, const std::uint8_t &x, const std::uint8_t &y){ mLevel[0] = this->mMotionData.mMotionBoth[dir][x][y]; mTimer[0] = 5; }
    void update(const std::uint8_t (&old_level)[4]);
    std::string _get_debug_str(){
        return ("lvl1: "
            + std::to_string(mLevel[0])
            + "| lvl2: "
            + std::to_string(mLevel[1])
            + "| lvl3: "
            + std::to_string(mLevel[2])
            + "| lvl4: "
            + std::to_string(mLevel[3])
            );
    }
private:
    std::uint8_t mLevel[4]{ e___5 };
    std::uint8_t mTimer[4]{ 0 };

    MotionData mMotionData{};

    inline void selectLevel(const ::uint8_t& value, const std::uint8_t& time);
    void updateTimer();
};

#endif