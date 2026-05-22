module;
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
        auto dur_vaules = Utils::vec_to_vec_mem(_notes, &Note::_dur);
        Tonic::ControlSequence metro = Tonic::ControlSequence(dur_vaules).step(1);
        // Load pitch
        Tonic::ControlVec pitch_values = Tonic::vec_to_vec_ctrl(_notes, &Note::_pitch)
            ._trigger(metro);
        Tonic::Generator tone = Tonic::SquareWaveBL().freq(pitch_values);
        // Create envelope
        Tonic::ADSR env = Tonic::ADSR()
            .attack(0.01)
            .decay(0.4)
            .sustain(0)
            .release(0)
            .doesSustain(false)
            .trigger(metro)
            ;
        Tonic::Generator output = tone * env;
        // Map output into synth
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
        return Synths::delay_filter(Synths::synth_simple(_notes));
    }

    Tonic::Generator synth_2(Notes const &_notes)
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