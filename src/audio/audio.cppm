module;
// Dependencies
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
// #include <Tonic.h>

// C++standard
#include <string>
#include <vector>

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
    bool _play_custom_track();
    bool _loop_custom_track();
    bool _play_audio_file(std::string const &_file_path);
    bool _loop_audio_file(std::string const &_file_path);
private:
    bool _file_2_track(MIX_Track* &_track, std::string const &_file_path);
    void _destroy_tag(std::string const &_tag);
    Tracks _get_tagged_tracks(std::string const &_tag);
private:
    MIX_Mixer *_mixer = nullptr;
};

