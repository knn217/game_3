module;
// Dependencies
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <Tonic.h>

// C++standard
#include <string>

export module audio.manager;

import singleton;
import utils;

using Tags   = std::vector<std::string>;
using Tracks = std::vector<MIX_Track*>;
export class AudioManager : public Singleton<AudioManager> {
public:
    AudioManager(){}
    ~AudioManager(){}

    bool _init();
    bool _create_custom_score();
    bool _play_audio_file(std::string const &_file_path);
    bool _loop_audio_file(std::string const &_file_path);
    void _feed_audio_stream(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount);
private:
    bool _load_audio_file(std::string const &_file_path, MIX_TrackStoppedCallback const &_callback, SDL_PropertiesID const &_options, Tags const &_tags = {});
    void _destroy_tag(std::string const &_tag);
    Tracks _get_tagged_tracks(std::string const &_tag);
private:
    Tonic::Synth _synth{};
    const int _channels = 1; // 2 for stereo, 1 for mono
    const unsigned int _sample_rate = 44100;
    std::uint8_t *_wav_data = nullptr;
    std::uint32_t _wav_data_len = 0;
    SDL_AudioStream *_aud_stream = nullptr;

    MIX_Mixer *_mixer = nullptr;
};

