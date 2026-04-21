module;
// Dependencies
#include <SDL3/SDL.h>

// C++standard
#include <string>

export module audio.manager;

import singleton;

export class AudioManager : public Singleton<AudioManager> {
public:
    AudioManager(){}
    ~AudioManager(){}

    bool _create_custom_score();
    bool _load_wav(std::string const &_wav_path);
};

