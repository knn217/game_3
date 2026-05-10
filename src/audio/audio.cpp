module;
// Dependencies
#include <SDL3/SDL.h>
#include <Tonic.h>

// C++standard
#include <string>

module audio.manager;

import utils;
import synths;

static SDL_AudioStream *stream = NULL;
static int current_sine_sample = 0;
static int note_sample_counter = 0;
static int note_index = 0;
static int in_silence = 0;

/* C major scale: do re mi fa sol la si do */
static const float notes[] = {
    261.63f, // do
    293.66f, // re
    329.63f, // mi
    349.23f, // fa
    392.00f, // sol
    440.00f, // la
    493.88f, // si
    523.25f  // do (high)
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
AudioManager::AudioManager()
{
    // You don't necessarily have to do this - it will default to 44100 if not set.
    Tonic::setSampleRate(this->_sample_rate);
    Tonic::Synth *synth_ptr = new Tonic::Synth();
    this->_synth = synth_ptr;
}

AudioManager::~AudioManager()
{
    delete static_cast<Tonic::Synth*>(this->_synth);
    this->_synth = nullptr;
}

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
    Tonic::Synth *synth_ptr = static_cast<Tonic::Synth*>(this->_synth);
    synth_ptr->fillBufferOfFloats(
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
    Synths::synth_1(this->_synth);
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