module;
// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>

export module custom.tonic_;

export
namespace Tonic {
namespace Tonic_{
    class ControlSequence_ : public ControlGenerator_
    {
    public:
        ControlSequence_() : lastClickTime_(0), isRunning_(true) {}
        void setBPMGen( ControlGenerator bpmGen ){ bpm_ = bpmGen; };
        void setStartTrigger(ControlGenerator gen){ startTrigger_ = gen; };
        void setStopTrigger(ControlGenerator gen){ stopTrigger_ = gen; };
    protected:
        double lastClickTime_;
        bool isRunning_;
        ControlGenerator bpm_;
        ControlGenerator startTrigger_;
        ControlGenerator stopTrigger_;
        void computeOutput(const SynthesisContext_ & context){
            if (startTrigger_.tick(context).triggered){
                lastClickTime_ = 0; // reset
                isRunning_ = true;
            }
            if(stopTrigger_.tick(context).triggered){
                isRunning_ = false;
            }
            if (isRunning_)
            {
                double sPerBeat = 60.0 / max(0.001, bpm_.tick(context).value);
                double delta = context.elapsedTime - lastClickTime_;
                if (delta >= 2 * sPerBeat || delta < 0){
                    // account for bpm interval outrunning tick interval or timer wrap-around
                    lastClickTime_ = context.elapsedTime;
                    output_.triggered = true;
                }
                else if (delta >= sPerBeat){
                    // account for drift
                    lastClickTime_ += sPerBeat;
                    output_.triggered = true;
                }
                else{
                    output_.triggered = false;
                }
            }
            else{
                output_.triggered = false;
            }
            output_.value = 1;
        }
    };
}
}

