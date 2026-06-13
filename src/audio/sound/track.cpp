module;
// Local headers
#include "../utils/pitch.h"

// Dependencies
#include <Tonic.h>

// C++ standard
#include <numeric>

module sound.track;

import synths;
import utils;

namespace Sound{
    float get_dur_sum(Synths::Notes const &_notes)
    {
        std::vector<float> durs = Utils::vec_to_vec_mem(_notes, &Synths::Note::_dur);
        float dur_sum = 0;
        for (auto const &_dur : durs) {
            dur_sum += _dur;
        }
        Utils::debug_printf("The total duration of notes is (%f)s", dur_sum);
        return dur_sum;
    }

    Tonic::Generator track_1(float &_dur_sum)
    {
        Synths::Notes notes{
            {._pitch=0         , ._amp=0.00, ._dur=0.01, ._env=0}, // fade in
            {._pitch=PITCH_A(3), ._amp=1.00, ._dur=0.20, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.70, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_E(4), ._amp=1.00, ._dur=0.40, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.60, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_A(4), ._amp=1.00, ._dur=0.60, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.80, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_E(5), ._amp=1.00, ._dur=0.80, ._env=1, ._attack=0.01, ._decay=0.40, ._sustain=0.30, ._sustain_lvl=0.90, ._release=0.29, ._exp = 1},
            {._pitch=PITCH_A(3), ._amp=1.00, ._dur=0.20, ._env=0},
            {._pitch=PITCH_E(4), ._amp=1.00, ._dur=0.40, ._env=0},
            {._pitch=PITCH_A(4), ._amp=1.00, ._dur=0.60, ._env=0},
            {._pitch=PITCH_E(5), ._amp=1.00, ._dur=0.80, ._env=0},
            {._pitch=0         , ._amp=0.00, ._dur=0.01, ._env=0}, // fade out
            // {._dur=DUR_ENDING},
        };
        _dur_sum = get_dur_sum(notes);
        return Synths::delay_filter(Synths::synth_simple(notes));
    }
}