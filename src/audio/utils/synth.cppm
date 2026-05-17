module;
// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>

export module synths;

import utils;

export namespace Tonic{
    class ControlVec : public Tonic::ControlSwitcher
    {
    public:
        ControlVec(){ this->inputIndex(this->_iter); }
        ~ControlVec(){}
        ControlVec& _trigger(Tonic::ControlGenerator _arg){ this->_iter.trigger(_arg); return (*this); }
        ControlVec& _load_vec(std::vector<float> const &_values)
        {
            this->setFloatInputs(_values);
            this->_iter.start(0).end(_values.size());
            return (*this);
        }
    protected:
        Tonic::ControlStepper _iter{};
    };

    template <typename T, typename MemberType>
    Tonic::ControlVec vec_to_vec_ctrl(std::vector<T> const &_items, MemberType T::*_member) {
        auto values = Utils::vec_to_vec_mem(_items, _member);
        Tonic::ControlVec tonic_vec{};
        return tonic_vec._load_vec(values);
    }
    float bpm_to_sec(float const &_bpm) { return 60.0f / _bpm; }
    float sec_to_bpm(float const &_sec) { return 60.0f / _sec; }
}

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

