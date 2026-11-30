#include "min_conflicts.hpp"

#include <limits>
#include <numeric>
#include <stdexcept>

namespace nqueens {

MinConflictsSolver::MinConflictsSolver(int n, std::uint32_t seed)
    : n_(n), rng_(seed) {
    if (n < 1) {
        throw std::invalid_argument("n must be at least 1");
    }
    queens_.assign(n, -1);
    cols_.assign(n, 0);
    diag_.assign(2 * n - 1, 0);
    antiDiag_.assign(2 * n - 1, 0);
    listed_.assign(n, 0);
    ties_.reserve(n);

    initialize();
    rebuildAttackedList();
}

void MinConflictsSolver::initialize() {
    // Columns not yet used by any queen; taken ones are swapped to the end.
    std::vector<int> freeCols(n_);
    std::iota(freeCols.begin(), freeCols.end(), 0);

    for (int row = 0; row < n_; ++row) {
        const int remaining = n_ - row;
        const bool scanAll = remaining <= kInitSamples;
        const int tries = scanAll ? remaining : kInitSamples;

        int bestIndex = 0;
        int bestAttacks = std::numeric_limits<int>::max();
        for (int t = 0; t < tries; ++t) {
            const int index = scanAll ? t : randomIndex(remaining);
            const int attacks = attacksAt(row, freeCols[index]);
            if (attacks < bestAttacks) {
                bestAttacks = attacks;
                bestIndex = index;
                if (attacks == 0) break;
            }
        }

        place(row, freeCols[bestIndex]);
        freeCols[bestIndex] = freeCols[remaining - 1];
    }
}

int MinConflictsSolver::attacksAt(int row, int col) const {
    return cols_[col] + diag_[row + col] + antiDiag_[row - col + n_ - 1];
}

void MinConflictsSolver::place(int row, int col) {
    // A queen joining a line with k queens creates k new attacking pairs.
    conflicts_ += attacksAt(row, col);
    queens_[row] = col;
    ++cols_[col];
    ++diag_[row + col];
    ++antiDiag_[row - col + n_ - 1];
}

void MinConflictsSolver::remove(int row) {
    const int col = queens_[row];
    --cols_[col];
    --diag_[row + col];
    --antiDiag_[row - col + n_ - 1];
    conflicts_ -= attacksAt(row, col);
    queens_[row] = -1;
}

void MinConflictsSolver::move(int row, int col) {
    remove(row);
    place(row, col);
    // Any pair this move created includes `row`, so listing it keeps the
    // invariant on attacked_.
    enlistIfAttacked(row);
}

void MinConflictsSolver::enlistIfAttacked(int row) {
    if (!listed_[row] && queenAttacks(row) > 0) {
        listed_[row] = 1;
        attacked_.push_back(row);
    }
}

void MinConflictsSolver::rebuildAttackedList() {
    for (int row : attacked_) listed_[row] = 0;
    attacked_.clear();
    for (int row = 0; row < n_; ++row) enlistIfAttacked(row);
}

int MinConflictsSolver::randomIndex(size_t size) {
    std::uniform_int_distribution<size_t> pick(0, size - 1);
    return static_cast<int>(pick(rng_));
}

int MinConflictsSolver::pickAttackedRow() {
    for (;;) {
        if (attacked_.empty()) {
            // Unreachable while the invariant holds; recover rather than spin.
            rebuildAttackedList();
        }
        const int index = randomIndex(attacked_.size());
        const int row = attacked_[index];
        if (queenAttacks(row) > 0) {
            return row;
        }
        // Stale entry: drop it (swap with last, O(1)).
        attacked_[index] = attacked_.back();
        attacked_.pop_back();
        listed_[row] = 0;
    }
}

int MinConflictsSolver::leastConflictedColumn(int row) {
    int fewest = std::numeric_limits<int>::max();
    ties_.clear();
    for (int col = 0; col < n_; ++col) {
        const int attacks = attacksAt(row, col);
        if (attacks < fewest) {
            fewest = attacks;
            ties_.clear();
        }
        if (attacks == fewest) {
            ties_.push_back(col);
        }
    }
    return ties_[randomIndex(ties_.size())];
}

void MinConflictsSolver::step() {
    if (solved()) {
        return;
    }
    const long long before = conflicts_;

    const int row = pickAttackedRow();
    remove(row);
    const int col = leastConflictedColumn(row);
    place(row, col);
    enlistIfAttacked(row);
    ++steps_;

    if (conflicts_ < before) {
        stalledSteps_ = 0;
    } else if (++stalledSteps_ > 1) {
        // Stuck on a plateau: perturb a random queen.
        move(randomIndex(n_), randomIndex(n_));
        stalledSteps_ = 0;
    }
}

bool MinConflictsSolver::solve(long long max_steps) {
    while (!solved() && (max_steps < 0 || steps_ < max_steps)) {
        step();
    }
    return solved();
}

}  // namespace nqueens
