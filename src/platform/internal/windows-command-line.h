// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#ifdef _WIN32

  #include <string>

namespace Flint::Internal {

  std::wstring escapeWindowsArgument(const std::wstring &argument);

}

#endif
