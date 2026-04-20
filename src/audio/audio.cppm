module;
// Dependencies
#include <SDL3/SDL.h>

export module audio.manager;

import singleton;

export class AudioManager : public Singleton<AudioManager> {
public:
    AudioManager(){}
    ~AudioManager(){}

    bool _init();
};

