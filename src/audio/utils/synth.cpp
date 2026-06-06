module;
// Local headers
#include "./pitch.h"

// Dependencies
#include <Tonic.h>

// C++ standard

module synths;

import utils;
import custom.tonic;

namespace Synths{
    Tonic::Generator synth_simple(Notes const &_notes)
    {
        // Set the beat per minute (bpm)
        auto durs = Utils::vec_to_vec_mem(_notes, &Note::_dur);
        Tonic::ControlSequence metro = Tonic::ControlSequence(durs).step(1);
        // Load pitch
        Tonic::ControlVec pitch_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_pitch)._trigger(metro);
        Tonic::ControlVec amp_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_amp)._trigger(metro);
        Tonic::ControlVec dur_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_dur)._trigger(metro);
        Tonic::ControlVec env_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_env)._trigger(metro);
        Tonic::ControlVec attack_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_attack)._trigger(metro);
        Tonic::ControlVec decay_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_decay)._trigger(metro);
        Tonic::ControlVec sustain_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_sustain)._trigger(metro);
        Tonic::ControlVec sustain_lvl_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_sustain_lvl)._trigger(metro);
        Tonic::ControlVec release_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_release)._trigger(metro);
        Tonic::ControlVec exp_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_exp)._trigger(metro);
        Tonic::ControlVec legato_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_legato)._trigger(metro);
        Tonic::Generator tone = Tonic::SquareWaveBL().freq(pitch_values);
        // Create envelope
        Tonic::ADSR env = Tonic::ADSR()
            .attack(attack_values * dur_values)
            .decay(decay_values * dur_values)
            .sustain(sustain_values * dur_values)
            .release(release_values * dur_values)
            .sustain(sustain_lvl_values)
            .exponential(exp_values != 0)
            .doesSustain(sustain_values != 0)
            .legato(legato_values != 0)
            .trigger(metro)
            ;
        Tonic::Generator env_on = (env_values == 0) * tone;
        Tonic::Generator env_off = (env_values != 0) * tone * env;
        Tonic::Generator output = (env_on + env_off) * amp_values;
        return output;
    }

    Tonic::Generator delay_filter(Tonic::Generator _generator)
    {
        Tonic::StereoDelay delay = Tonic::StereoDelay(3.0f,3.0f)
            .delayTimeLeft( 0.5 + Tonic::SineWave().freq(0.2) * 0.01)
            .delayTimeRight(0.55 + Tonic::SineWave().freq(0.23) * 0.01)
            .feedback(0.3)
            .dryLevel(0.8)
            .wetLevel(0.2)
            ;
        Tonic::Generator filterFreq = (Tonic::SineWave().freq(0.01) + 1) * 200 + 225;
        Tonic::LPF24 filter = Tonic::LPF24().Q(2).cutoff( filterFreq );
        Tonic::Generator output = _generator >> filter >> delay;
        return output;
    }

    Tonic::Generator synth_1(Notes const &_notes)
    {
        //Tonic is a collection of signal generators and processors
        Tonic::TriangleWave tone1 = Tonic::TriangleWave();
        Tonic::SineWave tone2 = Tonic::SineWave();
        Tonic::SineWave vibrato = Tonic::SineWave().freq(10);
        Tonic::SineWave tremolo = Tonic::SineWave().freq(1);
        //that you can combine using intuitive operators
        Tonic::Generator combinedSignal = (tone1 + tone2) * tremolo;
        //and plug in to one another
        float baseFreq = 200;
        tone1.freq(baseFreq + vibrato * 10);
        tone2.freq(baseFreq * 2 + vibrato * 20);
        // Tonic::ControlXYSpeed speed = Tonic::ControlXYSpeed().x(addParameter("x")).y(addParameter("y"));
        // Tonic::Generator outputGen = Tonic::RectWave().freq(100).pwm( 0.1 + (Tonic::SineWave().freq(0.1) + 1) * 0.1) * Tonic::SineWave().freq(1) >> Tonic::LPF12().cutoff(100 + 600 * speed);
        return combinedSignal;
    }
}