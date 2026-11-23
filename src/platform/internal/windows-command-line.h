// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#ifdef _WIN32

  #include "flint/core/api.h"

  #include <string>

namespace Flint::Internal {

  FLINT_TEST_API std::wstring escapeWindowsArgument(const std::wstring &argument);

}

#endif
