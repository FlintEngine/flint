// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#if defined(_WIN32)
  #if defined(FLINT_EXPORTS)
    #define FLINT_API __declspec(dllexport)
  #elif defined(FLINT_SHARED)
    #define FLINT_API __declspec(dllimport)
  #else
    #define FLINT_API
  #endif
#else
  #define FLINT_API
#endif

#if defined(FLINT_TESTS)
  #define FLINT_TEST_API FLINT_API
#else
  #define FLINT_TEST_API
#endif
