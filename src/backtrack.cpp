#include "backtrack.hpp"

#include <stdexcept>
#include <vector>

namespace nqueens {

std::optional<BacktrackResult> solve_backtrack(int n) {
    if (n < 1) {
        throw std::invalid_argument("n must be at least 1");
    }

    // Occupancy of each column and diagonal, so every check is O(1).
    std::vector<char> colUsed(n, 0);
    std::vector<char> diagUsed(2 * n - 1, 0);      // row + col
    std::vector<char> antiDiagUsed(2 * n - 1, 0);  // row - col + n - 1

    auto setOccupied = [&](int row, int col, char value) {
        colUsed[col] = value;
        diagUsed[row + col] = value;
        antiDiagUsed[row - col + n - 1] = value;
    };
    auto isFree = [&](int row, int col) {
        return !colUsed[col] && !diagUsed[row + col] && !antiDiagUsed[row - col + n - 1];
    };

    BacktrackResult result;
    Board& queens = result.board;
    queens.assign(n, -1);

    int row = 0;
    while (row >= 0) {
        if (row == n) {
            return result;
        }

        int col = queens[row];
        if (col >= 0) {
            setOccupied(row, col, 0);  // lift the queen before advancing it
        }
        for (++col; col < n; ++col) {
            ++result.steps;
            if (isFree(row, col)) {
                break;
            }
        }

        if (col < n) {
            queens[row] = col;
            setOccupied(row, col, 1);
            ++row;
        } else {
            queens[row] = -1;  // exhausted this row; backtrack
            --row;
        }
    }
    return std::nullopt;
}

}  // namespace nqueens
