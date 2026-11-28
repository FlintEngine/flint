// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"

#include <SDL3/SDL.h>

namespace Flint {
  /**
   * @brief A pausable, restartable elapsed-time clock.
   *
   * Tracks elapsed time in milliseconds using SDL_GetTicks().  The clock
   * starts in a stopped state; call start() or restart() before querying.
   */
  class Clock {
    public:
      /**
       * @brief Start the clock if it is currently stopped.
       *
       * Has no effect if the clock is already running. Resumes from the
       * time at which it was last stopped.
       */
      FLINT_API void start();

      /**
       * @brief Stop the clock, preserving the current elapsed time.
       *
       * Has no effect if the clock is not running.
       */
      FLINT_API void stop();

      /**
       * @brief Reset the elapsed time to zero and start the clock.
       */
      FLINT_API void restart();

      /**
       * @brief Return the elapsed time in milliseconds.
       *
       * Returns the accumulated time when stopped, or the live elapsed
       * time when running.
       */
      FLINT_API Uint64 getElapsedMilliseconds() const;

      /**
       * @brief Return the elapsed time in seconds.
       */
      FLINT_API float getElapsedSeconds() const;

      /**
       * @brief Return true if the clock is currently running.
       */
      FLINT_API bool isRunning() const;

    private:
      Uint64 m_startTime = 0;
      Uint64 m_pausedTime = 0;
      bool   m_running = false;
  };

  /**
   * @brief Utility for converting time values to milliseconds.
   */
  class Time {
    public:
      /**
       * @brief Convert milliseconds to the internal millisecond representation (identity).
       *
       * @param ms Duration in milliseconds.
       * @return The same value as a Uint64.
       */
      FLINT_API static Uint64 s_milliseconds(Uint64 ms);

      /**
       * @brief Convert seconds to milliseconds.
       *
       * @param sec Duration in seconds.
       * @return Equivalent duration in milliseconds, rounded to the nearest ms.
       */
      FLINT_API static Uint64 s_seconds(float sec);
  };
}
