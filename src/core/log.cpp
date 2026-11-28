// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/log.h"

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <string>

namespace Flint {
  namespace {
    std::shared_ptr<spdlog::logger> g_engineLogger;
    std::shared_ptr<spdlog::logger> g_applicationLogger;

    spdlog::level::level_enum toSpdlogLevel(LOG_LEVEL level) {
      switch (level) {
        case LOG_LEVEL::Trace:
          return spdlog::level::trace;
        case LOG_LEVEL::Debug:
          return spdlog::level::debug;
        case LOG_LEVEL::Info:
          return spdlog::level::info;
        case LOG_LEVEL::Warn:
          return spdlog::level::warn;
        case LOG_LEVEL::Error:
          return spdlog::level::err;
        case LOG_LEVEL::Critical:
          return spdlog::level::critical;
        case LOG_LEVEL::Off:
          return spdlog::level::off;
      }

      return spdlog::level::off;
    }

    std::shared_ptr<spdlog::logger> &getLogger(LOG_CHANNEL channel) {
      if (channel == LOG_CHANNEL::Engine) {
        return g_engineLogger;
      }

      return g_applicationLogger;
    }
  }

  void Log::init(std::string_view applicationName, LOG_LEVEL engineLevel,
                 LOG_LEVEL applicationLevel) {
    auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

    sink->set_pattern("%^[%T] [%n] [%l]%$ %v");

    g_engineLogger = std::make_shared<spdlog::logger>("FLINT", sink);

    g_applicationLogger = std::make_shared<spdlog::logger>(std::string(applicationName), sink);

    g_engineLogger->set_level(toSpdlogLevel(engineLevel));
    g_applicationLogger->set_level(toSpdlogLevel(applicationLevel));
  }

  bool Log::isInitialized() {
    return g_engineLogger && g_applicationLogger;
  }

  void Log::setLevel(LOG_CHANNEL channel, LOG_LEVEL level) {
    if (const auto &logger = getLogger(channel)) {
      logger->set_level(toSpdlogLevel(level));
    }
  }

  bool Log::shouldLog(LOG_CHANNEL channel, LOG_LEVEL level) {
    const auto &logger = getLogger(channel);
    return logger && logger->should_log(toSpdlogLevel(level));
  }

  void Log::write(LOG_CHANNEL channel, LOG_LEVEL level, std::string_view message) {
    auto &logger = getLogger(channel);

    if (!logger) {
      return;
    }

    logger->log(toSpdlogLevel(level), message);
  }
}
