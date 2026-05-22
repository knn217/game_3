module;
// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>

export module synths;

export namespace Synths{
    struct Note{
        float _pitch = 440;
        float _amp = 1;
        float _dur = 0.5;
        float _env = 1;
        float _attack = 0.01;
        float _decay = 0.4;
        float _sustain = 0;
        float _sustain_lvl = 0.7;
        float _release = 0;
        float _exp = 1;
        float _legato = 1;
    };
    using Notes = std::vector<Note>;
    Tonic::Generator synth_simple(Notes const &_notes);
    Tonic::Generator delay_filter(Tonic::Generator _generator);
    Tonic::Generator synth_1(Notes const &_notes);
}

