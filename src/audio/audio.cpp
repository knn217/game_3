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

#define TAG_LOOP        "loop"
#define TAG_PLAY        "play"
#define TAG_FILE        "file"
#define TAG_BACKGROUND  "background"

void clean_track_audio(MIX_Track *_track) {
    MIX_Audio *audio_ptr = MIX_GetTrackAudio(_track);
    if (audio_ptr){
        Utils::debug_printf("Track has valid adio, destroying audio too");
        MIX_DestroyAudio(audio_ptr); // Destroy audio too, this count as leak if not cleaned
    }
}

void clean_track_audstream(MIX_Track *_track) {
    SDL_AudioStream *audio_stream = MIX_GetTrackAudioStream(_track);
    if (audio_stream){
        Utils::debug_printf("Track has valid adio stream, destroying audio stream too");
        SDL_DestroyAudioStream(audio_stream); // Destroy audio stream too, this count as leak if not cleaned
    }
}

static void SDLCALL feed_audio_stream(void *_user_data, SDL_AudioStream *_audio_stream, int _additional_amount, int _total_amount)
{
    AudioManager::_get_singleton()._feed_audio_stream(_user_data, _audio_stream, _additional_amount, _total_amount);
}

void SDLCALL stop_callback_empty(void *_user_data, MIX_Track *_track) {}

void SDLCALL stop_callback_clean_synth(void *_user_data, MIX_Track *_track) {
    Tonic::Synth* synth_ptr = static_cast<Tonic::Synth*>(_user_data);
    delete synth_ptr;
}

void SDLCALL stop_callback_destroy(void *_user_data, MIX_Track *_track)
{
    Utils::debug_printf("Destroying track");
    MIX_StopTrack(_track, 0); // Stop track for safety
    clean_track_audstream(_track);
    clean_track_audio(_track);
    MIX_DestroyTrack(_track);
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
    Utils::debug_printf("Feeding audio stream");
    int buffer_frames = _additional_amount / (sizeof(float) * this->_channels);
    std::vector<float> buffer(buffer_frames * this->_channels);
    Tonic::Synth* synth_ptr = static_cast<Tonic::Synth*>(_user_data);
    synth_ptr->fillBufferOfFloats(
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

bool AudioManager::_play_custom_track()
{
    Utils::debug_printf("Playing custom track");
    // --------- MAKE A TRACK HERE -----------
    float dur_sum = 0;
    Tonic::Synth synth{};
    synth.setOutputGen(Sound::track_1(dur_sum) * 0.5);
    SDL_AudioSpec spec;
    spec.channels = this->_channels;
    spec.format = SDL_AUDIO_F32;
    spec.freq = this->_sample_rate;
    SDL_AudioStream *audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!audio_stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }
    // Calculate the exact audio buffer length from duration and sample rate
    // Send the entire track once
    int buffer_frames = dur_sum * this->_sample_rate;
    std::vector<float> buffer(buffer_frames * this->_channels);
    synth.fillBufferOfFloats(
        buffer.data(),
        buffer_frames,
        this->_channels
    );
    // Put data into buffer, this function internally handles large data, up to 1GB
    SDL_PutAudioStreamData(
        audio_stream,
        buffer.data(),
        buffer.size() * sizeof(float)
    );
    Utils::debug_printf("Buffer size: %u", buffer.size());
    // Play this audio stream through SDL mixer
    MIX_Track *track = MIX_CreateTrack(this->_mixer);
    if (!track) {
        Utils::debug_printf("Couldn't create a mixer track: %s, destroying the audio stream created", SDL_GetError());
        SDL_DestroyAudioStream(audio_stream);
        return false;
    }
    clean_track_audstream(track);
    MIX_SetTrackAudioStream(track, audio_stream);
    MIX_SetTrackStoppedCallback(track, stop_callback_destroy, nullptr);
    MIX_TagTrack(track, TAG_PLAY);
    MIX_PlayTrack(track, 0);
    return true;
}

bool AudioManager::_loop_custom_track()
{
    Utils::debug_printf("Looping custom track");
    // Destroy the previous loop tracks, and duplicated tracks that is tagged with this file
    this->_destroy_tag(TAG_LOOP);
    // --------- MAKE A TRACK HERE -----------
    float dur_sum = 0;
    Tonic::Synth *synth_ptr = new Tonic::Synth();
    synth_ptr->setOutputGen(Sound::track_1(dur_sum) * 0.5);
    SDL_AudioSpec spec;
    spec.channels = this->_channels;
    spec.format = SDL_AUDIO_F32;
    spec.freq = this->_sample_rate;
    // Looping the track infinitely by calling a callback
    SDL_AudioStream *audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed_audio_stream, static_cast<void*>(synth_ptr));
    if (!audio_stream) {
        Utils::debug_printf("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }
    // Play this audio stream through SDL mixer
    MIX_Track *track = MIX_CreateTrack(this->_mixer);
    if (!track) {
        Utils::debug_printf("Couldn't create a mixer track: %s", SDL_GetError());
        return false;
    }
    clean_track_audstream(track);
    MIX_SetTrackAudioStream(track, audio_stream);
    MIX_SetTrackStoppedCallback(track, stop_callback_clean_synth, static_cast<void*>(synth_ptr));
    MIX_TagTrack(track, TAG_LOOP);
    MIX_PlayTrack(track, 0);
    return true;
}

bool AudioManager::_play_audio_file(std::string const &_file_path)
{
    MIX_Track *track = nullptr;
    if (!this->_file_2_track(track, _file_path)){
        Utils::debug_printf("Couldn't create play options: %s", SDL_GetError());
        return false;
    }
    MIX_SetTrackStoppedCallback(track, stop_callback_destroy, nullptr);
    for (auto const &_tag : Tags{_file_path, TAG_FILE, TAG_PLAY}) { MIX_TagTrack(track, _tag.c_str()); }
    MIX_PlayTrack(track, 0);

    return true;
}

bool AudioManager::_loop_audio_file(std::string const &_file_path)
{
    // Destroy the previous loop tracks, and duplicated tracks that is tagged with this file
    this->_destroy_tag(_file_path);
    this->_destroy_tag(TAG_LOOP);
    // Create option for looping
    MIX_Track *track = nullptr;
    if (!this->_file_2_track(track, _file_path)) {
        Utils::debug_printf("Failed to load audio file");
        return false;
    }
    MIX_SetTrackStoppedCallback(track, stop_callback_empty, nullptr);
    for (auto const &_tag : Tags{_file_path, TAG_FILE, TAG_LOOP}) { MIX_TagTrack(track, _tag.c_str()); }
    MIX_PlayTrack(track, 0);
    // Set to loop after playing track with option = 0 (since option = 0 means no loop)
    MIX_SetTrackLoops(track, -1);

    return true;
}

bool AudioManager::_file_2_track(MIX_Track* &_track, std::string const &_file_path)
{
    Utils::debug_printf("Loading audio file: %s", _file_path.c_str());
    // Load audio file into mixer by path
    MIX_Audio *audio = MIX_LoadAudio(this->_mixer, _file_path.c_str(), false);
    if (!audio) {
        Utils::debug_printf("Couldn't load %s: %s", _file_path.c_str(), SDL_GetError());
        return false;
    }
    // Create track
    _track = MIX_CreateTrack(this->_mixer);
    if (!_track) {
        Utils::debug_printf("Couldn't create a mixer track: %s", SDL_GetError());
        return false;
    }
    MIX_SetTrackAudio(_track, audio);
    return true;
}

Tracks AudioManager::_get_tagged_tracks(std::string const &_tag)
{
    int count = 0;
    MIX_Track** track_ptrs = MIX_GetTaggedTracks(this->_mixer, _tag.c_str(), &count);

    Tracks track_list;

    if (track_ptrs && count > 0) {
        track_list.assign(track_ptrs, track_ptrs + count);
    }

    SDL_free(track_ptrs);
    return track_list;

}

void AudioManager::_destroy_tag(std::string const &_tag)
{
    Tracks tracks = this->_get_tagged_tracks(_tag);
    for (auto const &_track : tracks) {
        stop_callback_destroy(nullptr, _track);
    }
}
