module;
// Dependencies
#include <SDL3/SDL.h>
#include <Tonic.h>

// C++standard
#include <string>

export module audio.manager;

import singleton;

export class AudioManager : public Singleton<AudioManager> {
public:
    AudioManager(){ Tonic::setSampleRate(this->_sample_rate); }
    ~AudioManager(){}

    bool _create_custom_score();
    bool _load_wav(std::string const &_wav_path);
    void _feed_wav(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount);
    void _feed_audio_stream(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount);
private:
    // TODO: Find a way to fix c++20 module .cppm compatibility with tonic if possible
    // Temporary passing with void* for now, but dangerous
    Tonic::Synth _synth{};
    const int _channels = 1; // 2 for stereo, 1 for mono
    const unsigned int _sample_rate = 44100;
    std::uint8_t *_wav_data = nullptr;
    std::uint32_t _wav_data_len = 0;
    SDL_AudioStream *_aud_stream = nullptr;
};

