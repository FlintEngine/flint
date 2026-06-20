#pragma once
#include <algorithm>
#include <cctype>
#include <string>

namespace Flint {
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

    return std::equal(
      source.begin(), source.end(), target.begin(),
      [](unsigned char lhs, unsigned char rhs) { return std::tolower(lhs) == std::tolower(rhs); });
  }
}
