// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "windows-command-line.h"

#ifdef _WIN32

namespace Flint::Internal {

  std::wstring escapeWindowsArgument(const std::wstring &argument) {
    const bool needsQuoting = argument.empty() ||
                              argument.find_first_of(L" \t\n\v\"") != std::wstring::npos;

    if (!needsQuoting) {
      return argument;
    }

    std::wstring result;
    result.push_back(L'"');

    std::size_t backslashes = 0;

    for (const wchar_t character : argument) {
      if (character == L'\\') {
        ++backslashes;
        continue;
      }

      if (character == L'"') {
        result.append(backslashes * 2 + 1, L'\\');
        result.push_back(L'"');
      } else {
        result.append(backslashes, L'\\');
        result.push_back(character);
      }

      backslashes = 0;
    }

    result.append(backslashes * 2, L'\\');
    result.push_back(L'"');

    return result;
  }

}

#endif
