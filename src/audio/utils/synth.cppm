module;
// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>

export module synths;

export namespace Synths{
    struct Envelope {
        float _attack;
        float _decay;
        float _sustain;
        float _release;
    };
    struct Note : public Envelope {
        float _pitch;
        float _amp;
        float _bpm = 100; // Cannot be 0
    };
    using Notes = std::vector<Note>;
    Tonic::Generator synth_simple(Notes const &_notes);
    Tonic::Generator delay_filter(Tonic::Generator _generator);
    Tonic::Generator synth_1(Notes const &_notes);
    Tonic::Generator synth_2(Notes const &_notes);
}

