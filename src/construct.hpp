#pragma once

#include <optional>

#include "board.hpp"

namespace nqueens {

// Builds a solution directly in O(n) with no search, using the explicit
// construction from Hoffman, Loessi and Moore (1969). Numbering from 1, the
// columns are listed as all evens (2, 4, ...) followed by all odds
// (1, 3, ...), and row k gets the k-th column in the list. Two cases are
// patched up:
//   n % 6 == 2: swap 1 and 3 in the odd list and move 5 to its end;
//   n % 6 == 3: move 2 to the end of the evens, and 1 and 3 to the end of
//               the odds.
// Returns std::nullopt when no solution exists (n = 2 or 3). Throws
// std::invalid_argument for n < 1.
std::optional<Board> construct_solution(int n);

}  // namespace nqueens
