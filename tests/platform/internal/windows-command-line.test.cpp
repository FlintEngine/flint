// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#ifdef _WIN32

  #include "platform/internal/windows-command-line.h"

  #include <doctest.h>

TEST_CASE("Windows command arguments are escaped correctly") {
  using Flint::Internal::escapeWindowsArgument;

  CHECK(escapeWindowsArgument(L"hello") == L"hello");
  CHECK(escapeWindowsArgument(L"hello world") == L"\"hello world\"");
  CHECK(escapeWindowsArgument(L"") == L"\"\"");

  const std::wstring pathWithTrailingSlash = LR"(C:\some path\)";
  const std::wstring escapedPathWithTrailingSlash = LR"("C:\some path\\")";

  CHECK(escapeWindowsArgument(pathWithTrailingSlash) == escapedPathWithTrailingSlash);

  const std::wstring embeddedQuote = LR"(hello"world)";
  const std::wstring escapedEmbeddedQuote = LR"("hello\"world")";

  CHECK(escapeWindowsArgument(embeddedQuote) == escapedEmbeddedQuote);

  const std::wstring programFilesPath = LR"(C:\Program Files\Flint\)";
  const std::wstring escapedProgramFilesPath = LR"("C:\Program Files\Flint\\")";

  CHECK(escapeWindowsArgument(programFilesPath) == escapedProgramFilesPath);

  const std::wstring quotedText = LR"(say "hello")";
  const std::wstring escapedQuotedText = LR"("say \"hello\"")";

  CHECK(escapeWindowsArgument(quotedText) == escapedQuotedText);

  const std::wstring nastyArgument = LR"ARG(C:\path with spaces\\\"quoted"\)ARG";

  const std::wstring escapedNastyArgument = LR"ARG("C:\path with spaces\\\\\\\"quoted\"\\")ARG";

  CHECK(escapeWindowsArgument(nastyArgument) == escapedNastyArgument);
}

#endif
