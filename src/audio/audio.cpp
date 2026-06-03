module;
// Local headers
#include "./utils/pitch.h"

// Dependencies
#include <SDL3/SDL.h>
#include <Tonic.h>

// C++standard
#include <string>

module audio.manager;

import utils;
import sound.track;

/* C major scale: do re mi fa sol la si do */
static const float notes[] = {
    PITCH_C(4), // do
    PITCH_D(4), // re
    PITCH_E(4), // mi
    PITCH_F(4), // fa
    PITCH_G(4), // sol
    PITCH_A(4), // la
    PITCH_B(4), // si
    PITCH_C(5)  // do (high)
};

#define NUM_NOTES (sizeof(notes)/sizeof(notes[0]))

static void SDLCALL feed_wav(void *_user_data, SDL_AudioStream *_audio_stream, int _additional_amount, int _total_amount)
{
    AudioManager::_get_singleton()._feed_wav(_user_data, _audio_stream, _additional_amount, _total_amount);
}

static void SDLCALL feed_audio_stream(void *_user_data, SDL_AudioStream *_audio_stream, int _additional_amount, int _total_amount)
{
    AudioManager::_get_singleton()._feed_audio_stream(_user_data, _audio_stream, _additional_amount, _total_amount);
}

// ==============================================================================
void AudioManager::_feed_wav(void *_user_data, SDL_AudioStream *_audio_stream, int _additional_amount, int _total_amount)
{
    // feed more data to the stream. It will queue at the end, and trickle out as the hardware needs more data.
    // This function internally handles large data, up to 1GB
    SDL_PutAudioStreamData(_audio_stream, this->_wav_data, this->_wav_data_len);
}

void AudioManager::_feed_audio_stream(void *_user_data, SDL_AudioStream *_audio_stream, int _additional_amount, int _total_amount)
{
    int buffer_frames = _additional_amount / (sizeof(float) * this->_channels);
    std::vector<float> buffer(buffer_frames * this->_channels);
    this->_synth.fillBufferOfFloats(
        buffer.data(),
        buffer_frames,
        this->_channels
    );
    // This function internally handles large data, up to 1GB
    SDL_PutAudioStreamData(
        _audio_stream,
        buffer.data(),
        buffer.size() * sizeof(float)
    );
}

bool AudioManager::_create_custom_score()
{
    // --------- MAKE A TRACK HERE -----------
    this->_synth.setOutputGen(Sound::track_1() * 0.5);
    /* We're just playing a single thing here, so we'll use the simplified option.
       We are always going to feed audio in as mono, float32 data at 8000Hz.
       The stream will convert it to whatever the hardware wants on the other side. */
    SDL_AudioSpec spec;
    spec.channels = this->_channels;
    spec.format = SDL_AUDIO_F32;
    spec.freq = this->_sample_rate;
    this->_aud_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed_audio_stream, NULL);
    if (!this->_aud_stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    // SDL_OpenAudioDeviceStream starts the device paused. You have to tell it to start!
    SDL_ResumeAudioStreamDevice(this->_aud_stream);

    return true;
}

bool AudioManager::_load_wav(std::string const &_wav_path)
{
    Utils::debug_printf("Loading wav file: %s", _wav_path.c_str());
    /* Load the .wav file from wherever the app is being run from. */
    SDL_AudioSpec spec;
    // load WAV
    if (!SDL_LoadWAV(_wav_path.c_str(), &spec, &this->_wav_data, &this->_wav_data_len)) {
        Utils::debug_printf("Couldn't load .wav file: %s", SDL_GetError());
        return false;
    }
    // create stream
    this->_aud_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed_wav, NULL);
    if (!this->_aud_stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    /* SDL_OpenAudioDeviceStream starts the device paused. You have to tell it to start! */
    SDL_ResumeAudioStreamDevice(this->_aud_stream);

    return true;
}