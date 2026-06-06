module;
// Dependencies
#include <Tonic.h>

// C++standard
#include <vector>

export module sound.track;

export namespace Sound{
    Tonic::Generator track_1(float &_dur_sum);
}