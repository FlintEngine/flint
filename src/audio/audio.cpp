// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/audio/audio.h"

#include <SDL3/SDL.h>

#include <ranges>

namespace Flint {
  bool Audio::init() {
    if (m_initialized) {
      return true;
    }

    if (!MIX_Init()) {
      return false;
    }

    m_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!m_mixer) {
      MIX_Quit();
      return false;
    }

    m_initialized = true;
    return true;
  }

  void Audio::cleanup() {
    if (!m_initialized) {
      return;
    }

    for (const auto &track : m_tracks | std::views::values) {
      if (track) {
        MIX_DestroyTrack(track);
      }
    }
    m_tracks.clear();

    for (const auto &mixAudio : m_audioData | std::views::values) {
      if (mixAudio) {
        MIX_DestroyAudio(mixAudio);
      }
    }
    m_audioData.clear();

    if (m_mixer) {
      MIX_DestroyMixer(m_mixer);
      m_mixer = nullptr;
    }

    MIX_Quit();
    m_initialized = false;
  }

  int Audio::loadSound(const void *data, const size_t size) {
    if (!m_initialized) {
      return -1;
    }

    SDL_IOStream *io = SDL_IOFromConstMem(data, static_cast<int>(size));
    if (!io) {
      return -1;
    }

    MIX_Audio *mixAudio = MIX_LoadAudio_IO(m_mixer, io, false, true);
    if (!mixAudio) {
      return -1;
    }

    const int id = m_nextSoundId++;
    m_audioData[id] = mixAudio;

    return id;
  }

  bool Audio::playSound(const int id, const bool loop, const float volume, const float pitch) {
    if (!m_initialized || !m_audioData.contains(id)) {
      return false;
    }

    MIX_Track *track = getOrCreateTrack(id);
    if (!track) {
      return false;
    }

    if (!MIX_SetTrackAudio(track, m_audioData[id])) {
      return false;
    }

    if (!MIX_SetTrackGain(track, volume)) {
      return false;
    }

    if (!MIX_SetTrackFrequencyRatio(track, pitch)) {
      return false;
    }

    SDL_PropertiesID props = 0;
    if (loop) {
      props = SDL_CreateProperties();
      SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    }

    const bool result = MIX_PlayTrack(track, props);

    if (props) {
      SDL_DestroyProperties(props);
    }
    return result;
  }

  void Audio::pauseSound(const int id) {
    if (!m_tracks.contains(id)) {
      return;
    }

    if (MIX_Track *track = m_tracks[id]) {
      MIX_PauseTrack(track);
    }
  }

  void Audio::resumeSound(const int id) {
    if (!m_tracks.contains(id)) {
      return;
    }

    if (MIX_Track *track = m_tracks[id]) {
      MIX_ResumeTrack(track);
    }
  }

  bool Audio::isPaused(const int id) const {
    const auto it = m_tracks.find(id);
    if (it == m_tracks.end()) {
      return false;
    }
    return MIX_TrackPaused(it->second);
  }

  void Audio::stopSound(const int id) {
    if (!m_tracks.contains(id)) {
      return;
    }

    if (MIX_Track *track = m_tracks[id]) {
      MIX_StopTrack(track, 0);
    }
  }

  void Audio::stopAllSounds() {
    for (const auto track : m_tracks | std::views::values) {
      if (track) {
        MIX_StopTrack(track, 0);
      }
    }
  }

  void Audio::setVolume(const int id, const float volume) {
    if (!m_tracks.contains(id)) {
      return;
    }

    if (MIX_Track *track = m_tracks[id]) {
      MIX_SetTrackGain(track, volume);
    }
  }

  void Audio::setPitch(const int id, const float pitch) {
    if (!m_tracks.contains(id)) {
      return;
    }

    if (MIX_Track *track = m_tracks[id]) {
      MIX_SetTrackFrequencyRatio(track, pitch);
    }
  }

  void Audio::setLooping(const int id, const bool loop) {
    if (!m_tracks.contains(id)) {
      return;
    }

    MIX_Track *track = m_tracks[id];
    if (!track || !MIX_TrackPlaying(track)) {
      return;
    }

    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, loop ? -1 : 0);
    MIX_PlayTrack(track, props);
    SDL_DestroyProperties(props);
  }

  bool Audio::isPlaying(const int id) const {
    const auto it = m_tracks.find(id);
    if (it == m_tracks.end()) {
      return false;
    }

    return MIX_TrackPlaying(it->second);
  }

  void Audio::pauseAll() const {
    if (m_mixer) {
      MIX_PauseAllTracks(m_mixer);
    }
  }

  void Audio::resumeAll() const {
    if (m_mixer) {
      MIX_ResumeAllTracks(m_mixer);
    }
  }

  void Audio::setMasterVolume(const float volume) const {
    if (m_mixer) {
      MIX_SetMixerGain(m_mixer, volume);
    }
  }

  MIX_Track *Audio::getOrCreateTrack(const int soundId) {
    if (m_tracks.contains(soundId)) {
      return m_tracks[soundId];
    }
    MIX_Track *track = MIX_CreateTrack(m_mixer);
    if (track) {
      m_tracks[soundId] = track;
    }
    return track;
  }
}
