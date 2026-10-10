// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "core/internal/source-build-watcher.h"

#include <filesystem>

#include <doctest.h>

TEST_CASE("isExcluded matches whole path components") {
  const auto root = std::filesystem::temp_directory_path() / "flint-test";

  Flint::Internal::SourceBuildWatcher watcher({root / "src"}, {root / "src" / "module"},
                                              {
                                                  .executable = "noop",
                                                  .workingDirectory = root,
                                              });

  CHECK(watcher.isExcluded(root / "src/module/game-module.cpp"));

  CHECK_FALSE(watcher.isExcluded(root / "src/states/gameplay.cpp"));

  CHECK_FALSE(watcher.isExcluded(root / "src/modules-extra/thing.cpp"));
}
