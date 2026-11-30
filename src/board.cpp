#include "board.hpp"

#include <stdexcept>

namespace nqueens {

namespace {

long long pairs(long long k) { return k * (k - 1) / 2; }

}  // namespace

bool has_solution(int n) { return n == 1 || n >= 4; }

long long count_conflicts(const Board& board) {
    const int n = static_cast<int>(board.size());
    if (n == 0) {
        return 0;
    }
    std::vector<int> cols(n, 0);
    std::vector<int> diag(2 * n - 1, 0);      // indexed by row + col
    std::vector<int> antiDiag(2 * n - 1, 0);  // indexed by row - col + n - 1

    for (int row = 0; row < n; ++row) {
        const int col = board[row];
        if (col < 0 || col >= n) {
            throw std::invalid_argument("queen column out of range");
        }
        ++cols[col];
        ++diag[row + col];
        ++antiDiag[row - col + n - 1];
    }

    long long conflicts = 0;
    for (int c : cols) conflicts += pairs(c);
    for (int d : diag) conflicts += pairs(d);
    for (int d : antiDiag) conflicts += pairs(d);
    return conflicts;
}

bool is_valid_solution(const Board& board) {
    if (board.empty()) {
        return false;
    }
    const int n = static_cast<int>(board.size());
    for (int col : board) {
        if (col < 0 || col >= n) {
            return false;
        }
    }
    return count_conflicts(board) == 0;
}

std::string render(const Board& board) {
    const int n = static_cast<int>(board.size());
    std::string out;
    out.reserve(static_cast<size_t>(n) * (2 * n + 2));
    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            out += (board[row] == col) ? "|Q" : "| ";
        }
        out += "|\n";
    }
    return out;
}

}  // namespace nqueens
