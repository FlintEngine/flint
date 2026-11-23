// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/api.h"

#include <SDL3_mixer/SDL_mixer.h>

#include <memory>
#include <unordered_map>

namespace Flint {
  /**
   * @brief Manages audio playback via SDL3_mixer.
   *
   * Wraps an SDL_mixer device along with per-sound track and audio-data
   * lifetime management.  Sounds are identified by integer IDs returned from
   * loadSound().  The subsystem must be initialized with init() before any
   * other method is called.
   */
  class Audio {
    public:
      Audio() = default;

      ~Audio() {
        cleanup();
      }

      /**
       * @brief Initialize the audio subsystem and open the default playback device.
       *
       * @return true on success, false if SDL_mixer could not be initialized or
       *         the playback device could not be opened.
       */
      FLINT_API bool init();

      /**
       * @brief Release all audio resources and shut down SDL_mixer.
       *
       * Destroys every loaded track and audio buffer, then tears down the mixer
       * device.
       */
      FLINT_API void cleanup();

      /**
       * @brief Load a sound from an in-memory audio file.
       *
       * @param data Pointer to the raw audio file bytes.
       * @param size Number of bytes in @p data.
       * @return A positive integer ID that identifies the loaded sound, or -1
       *         on failure.
       */
      FLINT_API int loadSound(const void *data, const size_t size);

      /**
       * @brief Begin playback of a previously loaded sound.
       *
       * @param id     Sound ID returned by loadSound().
       * @param loop   If true the sound loops indefinitely until stopped.
       * @param volume Linear gain in [0, 1] (1.0 = original level).
       * @param pitch  Frequency ratio (1.0 = original pitch).
       * @return true if playback was started successfully, false otherwise.
       */
      FLINT_API bool playSound(int id, bool loop = false, float volume = 1.0f, float pitch = 1.0f);

      /**
       * @brief Pause playback of the given sound.
       *
       * The sound can be resumed with resumeSound().
       *
       * @param id Sound ID to pause.
       */
      FLINT_API void pauseSound(int id);

      /**
       * @brief Resume a paused sound.
       *
       * @param id Sound ID to resume.
       */
      FLINT_API void resumeSound(int id);

      /**
       * @brief Query whether a sound is currently paused.
       *
       * @param id Sound ID to query.
       * @return true if the sound is currently paused.
       */
      FLINT_API bool isPaused(const int id) const;

      /**
       * @brief Stop playback of a sound immediately.
       *
       * @param id Sound ID to stop.
       */
      FLINT_API void stopSound(int id);

      /**
       * @brief Stop all currently playing sounds immediately.
       */
      FLINT_API void stopAllSounds();

      /**
       * @brief Set the playback volume for a specific sound.
       *
       * @param id     Sound ID to adjust.
       * @param volume Linear gain in [0, 1].
       */
      FLINT_API void setVolume(int id, float volume);

      /**
       * @brief Set the playback pitch (frequency ratio) for a specific sound.
       *
       * @param id    Sound ID to adjust.
       * @param pitch Frequency ratio (1.0 = original pitch).
       */
      FLINT_API void setPitch(int id, float pitch);

      /**
       * @brief Change the looping state of a currently playing sound.
       *
       * If the sound is playing, it is restarted with the new loop flag while
       * preserving the current gain and pitch settings.
       *
       * @param id   Sound ID to modify.
       * @param loop true to loop indefinitely, false to play once.
       */
      FLINT_API void setLooping(int id, bool loop);

      /**
       * @brief Query whether a sound is currently playing (not stopped or finished).
       *
       * @param id Sound ID to query.
       * @return true if the sound's track is actively playing.
       */
      FLINT_API bool isPlaying(int id) const;

      /**
       * @brief Pause all tracks on the mixer device.
       */
      FLINT_API void pauseAll() const;

      /**
       * @brief Resume all tracks on the mixer device.
       */
      FLINT_API void resumeAll() const;

      /**
       * @brief Set the master output volume for the entire mixer.
       *
       * @param volume Linear gain in [0, 1] applied to all tracks combined.
       */
      FLINT_API void setMasterVolume(float volume) const;

    private:
      /**
       * @brief Return an existing track for @p soundId or create a new one.
       *
       * @param soundId Sound ID whose track is needed.
       * @return Pointer to the MIX_Track, or nullptr if creation failed.
       */
      MIX_Track *getOrCreateTrack(int soundId);

      bool       m_initialized = false;
      MIX_Mixer *m_mixer = nullptr;
      int        m_nextSoundId = 1;

      std::unordered_map<int, MIX_Audio *> m_audioData;
      std::unordered_map<int, MIX_Track *> m_tracks;
  };
}
