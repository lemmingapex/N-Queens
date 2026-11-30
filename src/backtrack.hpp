#pragma once

#include <optional>

#include "board.hpp"

namespace nqueens {

struct BacktrackResult {
    Board board;
    // Number of candidate squares examined before reaching the solution.
    long long steps = 0;
};

// Depth-first search, placing queens row by row and trying columns in
// ascending order. Returns the lexicographically first solution, or
// std::nullopt when none exists (n = 2 or 3). Throws std::invalid_argument
// for n < 1.
std::optional<BacktrackResult> solve_backtrack(int n);

}  // namespace nqueens
