module;
// Local headers
#include "../utils/pitch.h"

// Dependencies
#include <Tonic.h>

// C++ standard

module sound.track;

import synths;

namespace Sound{
    Tonic::Generator track_1()
    {
        Synths::Notes notes{
            {._pitch = PITCH_A(3), ._dur = 0.2f},
            {._pitch = PITCH_E(4), ._dur = 0.4f},
            {._pitch = PITCH_A(4), ._dur = 0.6f},
            {._pitch = PITCH_E(5), ._dur = 0.8f},
        };
        return Synths::delay_filter(Synths::synth_simple(notes));
    }
}