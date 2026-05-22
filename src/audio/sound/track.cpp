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
            {._pitch=PITCH_A(3), ._amp=1.00, ._dur=0.20, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.70, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_E(4), ._amp=1.00, ._dur=0.40, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.60, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_A(4), ._amp=1.00, ._dur=0.60, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.80, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_E(5), ._amp=1.00, ._dur=0.80, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.90, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_A(3), ._amp=1.00, ._dur=0.20, ._env=0},
            {._pitch=PITCH_E(4), ._amp=1.00, ._dur=0.40, ._env=0},
            {._pitch=PITCH_A(4), ._amp=1.00, ._dur=0.60, ._env=0},
            {._pitch=PITCH_E(5), ._amp=1.00, ._dur=0.80, ._env=0},
        };
        return Synths::delay_filter(Synths::synth_simple(notes));
    }
}