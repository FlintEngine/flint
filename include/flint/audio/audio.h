#pragma once
#include <memory>
#include <unordered_map>

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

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
      bool init() {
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

      /**
       * @brief Release all audio resources and shut down SDL_mixer.
       *
       * Destroys every loaded track and audio buffer, then tears down the mixer
       * device.
       */
      void cleanup() {
        if (!m_initialized) {
          return;
        }

        for (auto &[id, track] : m_tracks) {
          if (track) {
            MIX_DestroyTrack(track);
          }
        }
        m_tracks.clear();

        for (auto &[id, mixAudio] : m_audioData) {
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

      /**
       * @brief Load a sound from an in-memory audio file.
       *
       * @param data Pointer to the raw audio file bytes.
       * @param size Number of bytes in @p data.
       * @return A positive integer ID that identifies the loaded sound, or -1
       *         on failure.
       */
      int loadSound(const void *data, size_t size) {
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

        int id = m_nextSoundId++;
        m_audioData[id] = mixAudio;
        m_manualPausedState[id] = false;

        return id;
      }

      /**
       * @brief Begin playback of a previously loaded sound.
       *
       * @param id     Sound ID returned by loadSound().
       * @param loop   If true the sound loops indefinitely until stopped.
       * @param volume Linear gain in [0, 1] (1.0 = original level).
       * @param pitch  Frequency ratio (1.0 = original pitch).
       * @return true if playback was started successfully, false otherwise.
       */
      bool playSound(int id, bool loop = false, float volume = 1.0f, float pitch = 1.0f) {
        if (!m_initialized || m_audioData.find(id) == m_audioData.end()) {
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

        bool result = MIX_PlayTrack(track, props);

        if (props) {
          SDL_DestroyProperties(props);
        }

        m_manualPausedState[id] = false;
        return result;
      }

      /**
       * @brief Pause playback of the given sound.
       *
       * The sound can be resumed with resumeSound().
       *
       * @param id Sound ID to pause.
       */
      void pauseSound(int id) {
        if (m_tracks.find(id) == m_tracks.end()) {
          return;
        }

        if (MIX_Track *track = m_tracks[id]) {
          MIX_PauseTrack(track);
          m_manualPausedState[id] = true;

          bool nowPlaying = MIX_TrackPlaying(track);
          bool nowPaused = MIX_TrackPaused(track);
        }
      }

      /**
       * @brief Resume a paused sound.
       *
       * @param id Sound ID to resume.
       */
      void resumeSound(int id) {
        if (m_tracks.find(id) == m_tracks.end()) {
          return;
        }

        MIX_Track *track = m_tracks[id];
        if (track) {
          MIX_ResumeTrack(track);
          m_manualPausedState[id] = false;
          bool nowPlaying = MIX_TrackPlaying(track);
          bool nowPaused = MIX_TrackPaused(track);
        }
      }

      /**
       * @brief Query whether a sound is currently paused by a manual pauseSound() call.
       *
       * @param id Sound ID to query.
       * @return true if the sound was explicitly paused via pauseSound().
       */
      bool isPaused(const int id) const {
        auto it = m_manualPausedState.find(id);
        bool manual = (it != m_manualPausedState.end() && it->second);
        return manual;
      }

      /**
       * @brief Stop playback of a sound immediately.
       *
       * @param id Sound ID to stop.
       */
      void stopSound(int id) {
        if (m_tracks.find(id) == m_tracks.end()) {
          return;
        }

        MIX_Track *track = m_tracks[id];
        if (track) {
          MIX_StopTrack(track, 0);
          m_manualPausedState[id] = false;
        }
      }

      /**
       * @brief Stop all currently playing sounds immediately.
       */
      void stopAllSounds() {
        for (auto &[id, track] : m_tracks) {
          if (track) {
            MIX_StopTrack(track, 0);
            m_manualPausedState[id] = false;
          }
        }
      }

      /**
       * @brief Set the playback volume for a specific sound.
       *
       * @param id     Sound ID to adjust.
       * @param volume Linear gain in [0, 1].
       */
      void setVolume(int id, float volume) {
        if (m_tracks.find(id) == m_tracks.end()) {
          return;
        }

        MIX_Track *track = m_tracks[id];
        if (track) {
          MIX_SetTrackGain(track, volume);
        }
      }

      /**
       * @brief Set the playback pitch (frequency ratio) for a specific sound.
       *
       * @param id    Sound ID to adjust.
       * @param pitch Frequency ratio (1.0 = original pitch).
       */
      void setPitch(int id, float pitch) {
        if (m_tracks.find(id) == m_tracks.end()) {
          return;
        }

        MIX_Track *track = m_tracks[id];
        if (track) {
          MIX_SetTrackFrequencyRatio(track, pitch);
        }
      }

      /**
       * @brief Change the looping state of a currently playing sound.
       *
       * If the sound is playing, it is restarted with the new loop flag while
       * preserving the current gain and pitch settings.
       *
       * @param id   Sound ID to modify.
       * @param loop true to loop indefinitely, false to play once.
       */
      void setLooping(int id, bool loop) {
        if (m_tracks.find(id) == m_tracks.end()) {
          return;
        }

        MIX_Track *track = m_tracks[id];
        if (track && MIX_TrackPlaying(track)) {
          float currentGain = MIX_GetTrackGain(track);
          float currentPitch = MIX_GetTrackFrequencyRatio(track);
          stopSound(id);
          playSound(id, loop, currentGain, currentPitch);
        }
      }

      /**
       * @brief Query whether a sound is currently playing (not stopped or finished).
       *
       * @param id Sound ID to query.
       * @return true if the sound's track is actively playing.
       */
      bool isPlaying(int id) const {
        auto it = m_tracks.find(id);
        if (it == m_tracks.end()) {
          return false;
        }

        return MIX_TrackPlaying(it->second);
      }

      /**
       * @brief Pause all tracks on the mixer device.
       */
      void pauseAll() const {
        if (m_mixer) {
          MIX_PauseAllTracks(m_mixer);
        }
      }

      /**
       * @brief Resume all tracks on the mixer device.
       */
      void resumeAll() const {
        if (m_mixer) {
          MIX_ResumeAllTracks(m_mixer);
        }
      }

      /**
       * @brief Set the master output volume for the entire mixer.
       *
       * @param volume Linear gain in [0, 1] applied to all tracks combined.
       */
      void setMasterVolume(float volume) const {
        if (m_mixer) {
          MIX_SetMixerGain(m_mixer, volume);
        }
      }

    private:
      /**
       * @brief Return an existing track for @p soundId or create a new one.
       *
       * @param soundId Sound ID whose track is needed.
       * @return Pointer to the MIX_Track, or nullptr if creation failed.
       */
      MIX_Track *getOrCreateTrack(int soundId) {
        if (m_tracks.find(soundId) != m_tracks.end()) {
          return m_tracks[soundId];
        }

        MIX_Track *track = MIX_CreateTrack(m_mixer);
        if (track) {
          m_tracks[soundId] = track;
        }
        return track;
      }

      bool       m_initialized = false;
      MIX_Mixer *m_mixer = nullptr;
      int        m_nextSoundId = 1;

      std::unordered_map<int, MIX_Audio *> m_audioData;
      std::unordered_map<int, MIX_Track *> m_tracks;
      std::unordered_map<int, bool>        m_manualPausedState;
  };
}