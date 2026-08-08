// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include <algorithm>
#include <cctype>
#include <string>

namespace Flint {
  namespace Utilities {
    /**
     * @brief Case-insensitive Comparison of two strings.
     * @param source Primary string to test.
     * @param target String comparing against.
     * @return True if string matches regardless of casing, else will return false.
     */
    inline bool equalsIgnoreCase(const std::string &source, const std::string &target) {
      if (source.size() != target.size()) {
        return false;
      }

      return std::equal(source.begin(), source.end(), target.begin(),
                        [](unsigned char lhs, unsigned char rhs) {
                          return std::tolower(lhs) == std::tolower(rhs);
                        });
    }

    /**
     * @brief Removes leading and trailing whitespace from a string
     * @param value String reference being trimmed
     **/
    inline void trim(std::string &value) {
      const auto start = value.find_first_not_of(" \t\r\n\f\v");
      if (start == std::string::npos) {
        value.clear();
        return;
      }
      const auto end = value.find_last_not_of(" \t\r\n\f\v");

      value.erase(end + 1);
      value.erase(0, start);
    }
  }
}
