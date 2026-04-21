module;
// Dependencies
#include <SDL3/SDL.h>

// C++standard
#include <string>

module audio.manager;

import utils;

static SDL_AudioStream *stream = NULL;
static int current_sine_sample = 0;
static int note_sample_counter = 0;
static int note_index = 0;
static int in_silence = 0;

static Uint8 *wav_data = NULL;
static Uint32 wav_data_len = 0;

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

static void SDLCALL FeedWav(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount)
{
    if (SDL_GetAudioStreamQueued(stream) < (int)wav_data_len) {
        /* feed more data to the stream. It will queue at the end, and trickle out as the hardware needs more data. */
        SDL_PutAudioStreamData(stream, wav_data, wav_data_len);
    }
}

/* this function will be called (usually in a background thread) when the audio stream is consuming data. */
static void SDLCALL FeedTheAudioStreamMore(void *userdata, SDL_AudioStream *astream, int additional_amount, int total_amount)
{
    /* total_amount is how much data the audio stream is eating right now, additional_amount is how much more it needs
       than what it currently has queued (which might be zero!). You can supply any amount of data here; it will take what
       it needs and use the extra later. If you don't give it enough, it will take everything and then feed silence to the
       hardware for the rest. Ideally, though, we always give it what it needs and no extra, so we aren't buffering more
       than necessary. */
    additional_amount /= sizeof (float);  /* convert from bytes to samples */
    while (additional_amount > 0) {
        float samples[128];  /* this will feed 128 samples each iteration until we have enough. */
        const int total = SDL_min(additional_amount, SDL_arraysize(samples));
        int i;

        /* generate do re mi */
        for (i = 0; i < total; i++) {
            float sample = 0.0f;
            if (!in_silence) {
                float freq = notes[note_index];
                float phase = current_sine_sample * freq / 8000.0f;
                sample = SDL_sinf(phase * 2 * SDL_PI_F);
            }
            samples[i] = sample;
            current_sine_sample++;
            note_sample_counter++;
            if (!in_silence) {
                /* each note lasts 0.5s = 4000 samples */
                if (note_sample_counter >= 4000) {
                    note_sample_counter = 0;
                    note_index++;
                    if (note_index >= NUM_NOTES) {
                        note_index = 0;
                        in_silence = 1;  /* switch to silence */
                    }
                }
            } else {
                /* silence lasts 1s = 8000 samples */
                if (note_sample_counter >= 8000) {
                    note_sample_counter = 0;
                    in_silence = 0;  /* restart melody */
                }
            }
        }

        /* wrapping around to avoid floating-point errors */
        current_sine_sample %= 8000;

        /* feed the new data to the stream. It will queue at the end, and trickle out as the hardware needs more data. */
        SDL_PutAudioStreamData(astream, samples, total * sizeof (float));
        additional_amount -= total;  /* subtract what we've just fed the stream. */
    }
}

bool AudioManager::_create_custom_score()
{
    /* We're just playing a single thing here, so we'll use the simplified option.
       We are always going to feed audio in as mono, float32 data at 8000Hz.
       The stream will convert it to whatever the hardware wants on the other side. */
    SDL_AudioSpec spec;
    spec.channels = 1;
    spec.format = SDL_AUDIO_F32;
    spec.freq = 8000;
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, FeedTheAudioStreamMore, NULL);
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
    if (!SDL_LoadWAV(_wav_path.c_str(), &spec, &wav_data, &wav_data_len)) {
        Utils::debug_printf("Couldn't load .wav file: %s", SDL_GetError());
        return false;
    }
    // create stream
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, FeedWav, NULL);
    if (!stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    /* SDL_OpenAudioDeviceStream starts the device paused. You have to tell it to start! */
    SDL_ResumeAudioStreamDevice(stream);

    return true;
}