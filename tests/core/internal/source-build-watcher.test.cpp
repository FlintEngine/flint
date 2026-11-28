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

TEST_CASE("excluded directory with trailing separator is excluded") {
  const auto root = std::filesystem::temp_directory_path() / "flint-test";

  const auto excluded = (root / "src/module") / "";

  Flint::Internal::SourceBuildWatcher watcher({root / "src"}, {excluded},
                                              {
                                                  .executable = "noop",
                                                  .workingDirectory = root,
                                              });

  CHECK(watcher.isExcluded(root / "src/module/game-module.cpp"));
  CHECK_FALSE(watcher.isExcluded(root / "src/modules-extra/thing.cpp"));
}

TEST_CASE("empty build working directory uses current directory") {
  CHECK_NOTHROW(Flint::Internal::SourceBuildWatcher({"src"}, {"src/module"},
                                                    {
                                                        .executable = "noop",
                                                        .workingDirectory = {},
                                                    }));
}

TEST_CASE("empty build working directory resolves relative exclusions from current directory") {
  const auto relativeExcluded = std::filesystem::path{"src/module"};

  Flint::Internal::SourceBuildWatcher watcher({"src"}, {relativeExcluded},
                                              {
                                                  .executable = "noop",
                                                  .workingDirectory = {},
                                              });

  const auto expected = std::filesystem::current_path() / "src/module/game-module.cpp";

  CHECK(watcher.isExcluded(expected));
}
