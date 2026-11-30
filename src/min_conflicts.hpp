#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "board.hpp"

namespace nqueens {

// Min-conflicts local search.
//
// Initialization is O(n): rows are filled in order, each taking a column not
// yet used by another queen. Of up to kInitSamples random unused columns, it
// picks the first with no diagonal attacks, or else the least-attacked one.
// The starting board therefore has no column conflicts and few diagonal ones.
//
// Each step picks a random attacked queen and moves it to the column in its
// row that attacks the fewest other queens, breaking ties at random (O(n)).
// If the conflict count stalls for two steps in a row, a random queen goes to
// a random column to escape the plateau.
//
// Column and diagonal counts, the total conflict count and the list of
// attacked queens are kept up to date with each move, so conflicts() is O(1).
class MinConflictsSolver {
public:
    // How many unused columns initialization samples per row.
    static constexpr int kInitSamples = 32;

    // Throws std::invalid_argument for n < 1.
    MinConflictsSolver(int n, std::uint32_t seed);

    const Board& board() const { return queens_; }
    long long conflicts() const { return conflicts_; }
    long long steps() const { return steps_; }
    bool solved() const { return conflicts_ == 0; }

    // Performs one min-conflicts move (no-op once solved).
    void step();

    // Steps until solved or until max_steps total steps have been taken
    // (negative = no limit). Returns solved().
    bool solve(long long max_steps = -1);

private:
    int n_;
    std::mt19937 rng_;
    Board queens_;
    std::vector<int> cols_;
    std::vector<int> diag_;      // row + col
    std::vector<int> antiDiag_;  // row - col + n - 1
    long long conflicts_ = 0;
    long long steps_ = 0;
    int stalledSteps_ = 0;
    std::vector<int> ties_;  // scratch space for random tie-breaking

    // Rows that may hold an attacked queen. Invariant: every attacking pair
    // has at least one of its two rows in this list, so it is never empty
    // while conflicts remain. Rows whose queen is no longer attacked are
    // pruned lazily when sampled.
    std::vector<int> attacked_;
    std::vector<char> listed_;

    void initialize();
    // Number of queens on the column and both diagonals through (row, col).
    // With the row's own queen lifted, this is how many queens a queen
    // placed there would attack.
    int attacksAt(int row, int col) const;
    // Number of other queens attacking the queen in `row`.
    int queenAttacks(int row) const { return attacksAt(row, queens_[row]) - 3; }
    void place(int row, int col);
    void remove(int row);
    void move(int row, int col);
    void enlistIfAttacked(int row);
    void rebuildAttackedList();
    int randomIndex(size_t size);
    int pickAttackedRow();
    int leastConflictedColumn(int row);
};

}  // namespace nqueens
