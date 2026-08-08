// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/time/time.h"

namespace Flint {
  void Clock::start() {
    if (!m_running) {
      m_startTime = SDL_GetTicks() - m_pausedTime;
      m_running = true;
      m_pausedTime = 0;
    }
  }

  void Clock::stop() {
    if (m_running) {
      m_pausedTime = SDL_GetTicks() - m_startTime;
      m_running = false;
    }
  }

  void Clock::restart() {
    m_startTime = SDL_GetTicks();
    m_pausedTime = 0;
    m_running = true;
  }

  Uint64 Clock::getElapsedMilliseconds() const {
    return m_running ? (SDL_GetTicks() - m_startTime) : m_pausedTime;
  }

  float Clock::getElapsedSeconds() const {
    return getElapsedMilliseconds() / 1000.f;
  }

  bool Clock::isRunning() const {
    return m_running;
  }

  Uint64 Time::s_milliseconds(Uint64 ms) {
    return ms;
  }

  Uint64 Time::s_seconds(float sec) {
    if (sec <= 0.0f) {
      return 0;
    }
    return static_cast<Uint64>(sec * 1000.0f + 0.5f);
  }
}
