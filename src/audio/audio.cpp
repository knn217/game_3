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
import synths;
import custom.tonic;

static SDL_AudioStream *stream = NULL;
static int current_sine_sample = 0;
static int note_sample_counter = 0;
static int note_index = 0;
static int in_silence = 0;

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

static void SDLCALL feed_wav(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount)
{
    AudioManager::_get_singleton()._feed_wav(userdata, astream, additional_amount, total_amount);
}

static void SDLCALL feed_audio_stream(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount)
{
    AudioManager::_get_singleton()._feed_audio_stream(userdata, astream, additional_amount, total_amount);
}

// ==============================================================================
void AudioManager::_feed_wav(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount)
{
    if (SDL_GetAudioStreamQueued(stream) < (int)this->_wav_data_len) {
        /* feed more data to the stream. It will queue at the end, and trickle out as the hardware needs more data. */
        SDL_PutAudioStreamData(stream, this->_wav_data, this->_wav_data_len);
    }
}

void AudioManager::_feed_audio_stream(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount)
{
    int nBufferFrames = additional_amount / (sizeof(float) * this->_channels);
    std::vector<float> buffer(nBufferFrames * this->_channels);
    this->_synth.fillBufferOfFloats(
        buffer.data(),
        nBufferFrames,
        this->_channels
    );
    SDL_PutAudioStreamData(
        astream,
        buffer.data(),
        buffer.size() * sizeof(float)
    );
}

bool AudioManager::_create_custom_score()
{
    // --------- MAKE A SYNTH HERE -----------
    Synths::Notes notes{
        {._pitch = PITCH_A(3), ._bpm = Tonic::sec_to_bpm(0.5)},
        {._pitch = PITCH_E(4), ._bpm = Tonic::sec_to_bpm(1.5)},
        {._pitch = PITCH_A(4), ._bpm = Tonic::sec_to_bpm(1)},
        {._pitch = PITCH_E(5), ._bpm = Tonic::sec_to_bpm(2)},
    };
    this->_synth.setOutputGen(Synths::synth_1(notes) * 0.5);
    /* We're just playing a single thing here, so we'll use the simplified option.
       We are always going to feed audio in as mono, float32 data at 8000Hz.
       The stream will convert it to whatever the hardware wants on the other side. */
    SDL_AudioSpec spec;
    spec.channels = this->_channels;
    spec.format = SDL_AUDIO_F32;
    spec.freq = this->_sample_rate;
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed_audio_stream, NULL);
    if (!stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    /* SDL_OpenAudioDeviceStream starts the device paused. You have to tell it to start! */
    SDL_ResumeAudioStreamDevice(stream);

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
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed_wav, NULL);
    if (!stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    /* SDL_OpenAudioDeviceStream starts the device paused. You have to tell it to start! */
    SDL_ResumeAudioStreamDevice(stream);

    return true;
}