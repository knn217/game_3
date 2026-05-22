module;
// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>

export module custom.tonic;

import utils;
import custom.tonic_;

export namespace Tonic{
    class ControlVec : public ControlSwitcher
    {
    public:
        ControlVec(){ this->inputIndex(this->_iter); }
        ~ControlVec(){}
        ControlVec& _trigger(ControlGenerator const &_arg){ this->_iter.trigger(_arg); return (*this); }
        ControlVec& _load_vec(std::vector<float> const &_values)
        {
            this->setFloatInputs(_values);
            this->_iter.start(0).end(_values.size());
            return (*this);
        }
        // Public iter, can be modified externally for custo step, direction,...
        ControlStepper _iter{};
    };

    class ControlSequence : public TemplatedControlGenerator<Tonic_::ControlSequence_>{
    public:
        ControlSequence(std::vector<float> const &_values = {120}){
            gen()->_set_durs(_values);
        }
        TONIC_MAKE_CTRL_GEN_SETTERS(ControlSequence, step, _set_step);
        TONIC_MAKE_CTRL_GEN_SETTERS(ControlSequence, start_trigger, _set_start_trigger);
        TONIC_MAKE_CTRL_GEN_SETTERS(ControlSequence, stop_trigger, _set_stop_trigger);
    };

    template <typename Type, typename Owner, typename MemberType>
    ControlVec vec_to_vec_ctrl(std::vector<Type> const &_items, MemberType Owner::*_member) {
        auto values = Utils::vec_to_vec_mem(_items, _member);
        ControlVec tonic_vec{};
        return tonic_vec._load_vec(values);
    }
    float bpm_to_sec(float const &_bpm) { return 60.0f / _bpm; }
    float sec_to_bpm(float const &_sec) { return 60.0f / _sec; }
}
