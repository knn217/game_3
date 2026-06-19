module;
// Local headers
#include "../utils/pitch.h"

// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>
#include <cstdint>

export module custom.tonic_;

import utils;

export
namespace Tonic {
namespace Tonic_{
    class ControlSequence_ : public ControlGenerator_
    {
    public:
        ControlSequence_() : _last_click_time(0), _is_running(true), _iter(0) {}
        void _set_durs(std::vector<float> const &_values){ this->_durs = _values; };
        void _set_step(ControlGenerator _gen){ this->_step = _gen; };
        void _set_start_trigger(ControlGenerator _gen){ this->_start_trigger = _gen; };
        void _set_stop_trigger(ControlGenerator _gen){ this->_stop_trigger = _gen; };
    protected:
        double _last_click_time = 0;
        bool _is_running = false;
        std::vector<float> _durs{};
        std::size_t _iter = 0;
        ControlGenerator _step;
        ControlGenerator _start_trigger;
        ControlGenerator _stop_trigger;
        void _iterate(const SynthesisContext_ & context){
            std::int8_t step = this->_step.tick(context).value;
            this->_iter += step;
            this->_iter %= this->_durs.size();
        }
        void computeOutput(const SynthesisContext_ & context){
            if (this->_start_trigger.tick(context).triggered){
                this->_last_click_time = 0; // reset
                this->_is_running = true;
            }
            if (this->_stop_trigger.tick(context).triggered){
                this->_is_running = false;
            }
            if (DUR_ENDING == this->_durs[this->_iter]){
                // Utils::debug_printf("Metronome ends now");
                this->_is_running = false;
            }
            if (this->_is_running)
            {
                double sPerBeat = this->_durs[this->_iter];
                // double sPerBeat = 0.5;
                double delta = context.elapsedTime - this->_last_click_time;
                // Utils::debug_printf("Current iter: (%d) | Current dur: (%f)s | delta: (%f)", this->_iter, sPerBeat, delta);
                if (delta >= 2 * sPerBeat || delta < 0){
                    // account for bpm interval outrunning tick interval or timer wrap-around
                    this->_last_click_time = context.elapsedTime;
                    this->output_.triggered = true;
                    this->_iterate(context);
                }
                else if (delta >= sPerBeat){
                    // account for drift
                    this->_last_click_time += sPerBeat;
                    this->output_.triggered = true;
                    this->_iterate(context);
                }
                else{
                    this->output_.triggered = false;
                }
            }
            else{
                this->output_.triggered = false;
            }
            this->output_.value = 1;
        }
    };
}
}

