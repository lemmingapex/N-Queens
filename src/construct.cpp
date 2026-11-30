#include "construct.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace nqueens {

std::optional<Board> construct_solution(int n) {
    if (n < 1) {
        throw std::invalid_argument("n must be at least 1");
    }
    if (!has_solution(n)) {
        return std::nullopt;
    }

    // Built 1-based to match the published construction, converted at the end.
    std::vector<int> evens;
    std::vector<int> odds;
    evens.reserve(n / 2);
    odds.reserve(n - n / 2);
    for (int col = 2; col <= n; col += 2) evens.push_back(col);
    for (int col = 1; col <= n; col += 2) odds.push_back(col);

    const int remainder = n % 6;
    if (remainder == 2) {
        // 1, 3, 5, 7, ... -> 3, 1, 7, ..., 5
        std::swap(odds[0], odds[1]);
        odds.erase(odds.begin() + 2);  // the 5
        odds.push_back(5);
    } else if (remainder == 3) {
        // 2, 4, 6, ... -> 4, 6, ..., 2
        std::rotate(evens.begin(), evens.begin() + 1, evens.end());
        // 1, 3, 5, 7, ... -> 5, 7, ..., 1, 3
        std::rotate(odds.begin(), odds.begin() + 2, odds.end());
    }

    Board board;
    board.reserve(n);
    for (int col : evens) board.push_back(col - 1);
    for (int col : odds) board.push_back(col - 1);
    return board;
}

}  // namespace nqueens
