#pragma once

#include <string>
#include <vector>

namespace nqueens {

// A board holds one queen per row: board[row] is the column of that row's queen.
using Board = std::vector<int>;

// True when an n-queens solution exists (n == 1 or n >= 4).
bool has_solution(int n);

// Number of attacking queen pairs (same column or diagonal). Runs in O(n).
// Throws std::invalid_argument if any column is outside [0, n).
long long count_conflicts(const Board& board);

// True when the board has a queen in every row, every column is in range,
// and no two queens attack each other.
bool is_valid_solution(const Board& board);

// ASCII rendering, one line per row, e.g. "| |Q| | |\n".
std::string render(const Board& board);

}  // namespace nqueens
