#if 0

// Local headers
#include "motion_handler.h"

inline bool inRange(int val, int low, int high)
{
    return (low <= val) && (val <= high);
}

inline void MotionHandler::selectLevel(const std::uint8_t &value, const std::uint8_t &time)
{
    if      (inRange(value, e__24, e__42) && value != mLevel[1]) { mLevel[1] = value; mTimer[1] = time; }    // level 2
    else if (inRange(value, e_248, e_426) && value != mLevel[2]) { mLevel[2] = value; mTimer[2] = time; }    // level 3
    else if (inRange(value, e_360, e_dcb) && value != mLevel[3]) { mLevel[3] = value; mTimer[3] = time; }    // level 4
    else {}
    return;
}

void MotionHandler::updateTimer()
{
    if (0 < mTimer[1]) { mTimer[1]--; } else { mLevel[1] = 0; }
    if (0 < mTimer[2]) { mTimer[2]--; } else { mLevel[2] = 0; }
    if (0 < mTimer[3]) { mTimer[3]--; } else { mLevel[3] = 0; }
}

void MotionHandler::update(const std::uint8_t (&old_level)[4])
{
    // Step 1: Get the motion sequence from old_level->current_level
    std::uint8_t temp_0 = this->mMotionData.mMotionSeq[old_level[0]][mLevel[0]];
    std::uint8_t temp_1 = this->mMotionData.mMotionSeq[old_level[1]][mLevel[0]];
    std::uint8_t temp_2 = this->mMotionData.mMotionSeq[old_level[2]][mLevel[0]];

#define INPUT_BUFFER_TIME 16 // change this value for stricter/easier motion input

    // Step 2: Select the current level to update based on the sequence's value
    this->selectLevel(temp_0, INPUT_BUFFER_TIME);
    this->selectLevel(temp_1, INPUT_BUFFER_TIME);
    this->selectLevel(temp_2, INPUT_BUFFER_TIME);

    // Step 3: Update timers and erase levels which timer ran out 
    this->updateTimer();
}

#endif