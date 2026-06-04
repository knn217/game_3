module;
// Local headers
#include "./utils/pitch.h"

// Dependencies
#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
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

static void SDLCALL feed_audio_stream(void *_user_data, SDL_AudioStream *_audio_stream, int _additional_amount, int _total_amount)
{
    AudioManager::_get_singleton()._feed_audio_stream(_user_data, _audio_stream, _additional_amount, _total_amount);
}

void SDLCALL stop_callback_destroy(void *_user_data, MIX_Track *_track)
{
    MIX_DestroyAudio(MIX_GetTrackAudio(_track));
    MIX_DestroyTrack(_track);
}

void SDLCALL stop_callback_loop(void *_user_data, MIX_Track *_track)
{
    stop_callback_destroy(_user_data, _track);
    AudioManager::_get_singleton()._loop_audio_file();
}

// ==============================================================================
bool AudioManager::_init()
{
    Tonic::setSampleRate(this->_sample_rate);
    if (!MIX_Init()) {
        Utils::debug_printf("Couldn't init SDL_mixer library: %s", SDL_GetError());
        return false;
    }
    // Create a mixer on the default audio device. Don't care about the specific audio format.
    this->_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!this->_mixer) {
        Utils::debug_printf("Couldn't create mixer on default device: %s", SDL_GetError());
        return false;
    }
    return true;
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

bool AudioManager::_play_audio_file(std::string const &_file_path)
{
    return this->_load_audio_file(_file_path, stop_callback_destroy);
}

bool AudioManager::_loop_audio_file(std::string const &_file_path)
{
    if (this->_looping) {
        // Stop current loop 1st
    }
    this->_loop_file = _file_path;
    return this->_load_audio_file(this->_loop_file, stop_callback_loop);
}

bool AudioManager::_load_audio_file(std::string const &_file_path, MIX_TrackStoppedCallback const &_callback)
{
    Utils::debug_printf("Loading audio file: %s", _file_path.c_str());
    // Load audio file into mixer by path
    MIX_Audio *audio = MIX_LoadAudio(this->_mixer, _file_path.c_str(), false);
    if (!audio) {
        Utils::debug_printf("Couldn't load %s: %s", _file_path.c_str(), SDL_GetError());
        return false;
    }
    // Create track
    MIX_Track *track = MIX_CreateTrack(this->_mixer);
    if (!track) {
        Utils::debug_printf("Couldn't create a mixer track: %s", SDL_GetError());
        return false;
    }
    MIX_SetTrackAudio(track, audio);
    // Play track immediately
    MIX_PlayTrack(track, 0);
    MIX_SetTrackStoppedCallback(track, _callback, nullptr);

    return true;
}

