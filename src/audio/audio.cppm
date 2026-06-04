module;
// Dependencies
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <Tonic.h>

// C++standard
#include <string>

export module audio.manager;

import singleton;

export class AudioManager : public Singleton<AudioManager> {
public:
    AudioManager(){}
    ~AudioManager(){}

    bool _init();
    bool _create_custom_score();
    bool _play_audio_file(std::string const &_file_path);
    bool _loop_audio_file(std::string const &_file_path);
    bool _loop_audio_file() { return this->_loop_audio_file(this->_loop_file); }
    void _feed_audio_stream(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount);
private:
    bool _load_audio_file(std::string const &_file_path, MIX_TrackStoppedCallback const &_callback);
private:
    // TODO: Find a way to fix c++20 module .cppm compatibility with tonic if possible
    // Temporary passing with void* for now, but dangerous
    Tonic::Synth _synth{};
    const int _channels = 1; // 2 for stereo, 1 for mono
    const unsigned int _sample_rate = 44100;
    std::uint8_t *_wav_data = nullptr;
    std::uint32_t _wav_data_len = 0;
    SDL_AudioStream *_aud_stream = nullptr;

    MIX_Mixer *_mixer = nullptr;
    std::string _loop_file = "";
    bool _looping = false;
};

