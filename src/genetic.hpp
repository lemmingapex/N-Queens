#pragma once

#include <cstdint>
#include <functional>

#include "board.hpp"

namespace nqueens {

struct GeneticParams {
    // Number of boards in each generation. Must be at least 2.
    int population_size = 512;
    // Fraction of the fittest boards that survive unchanged and breed the
    // rest of the next generation. Must be in (0, 1).
    double survival_rate = 0.05;
    // Mutation strength: each mutated board gets floor(rate * n) random row
    // swaps, and at least one whenever the rate is non-zero. Must be in [0, 1].
    double mutation_rate = 0.125;
    // Stop after this many generations; negative means run until solved.
    long long max_generations = -1;
};

// Sensible defaults for an n-queens board, as used by the Genetic CLI.
GeneticParams default_genetic_params(int n);

struct GeneticResult {
    Board best;              // fittest board found
    long long conflicts = 0;  // conflicts on `best`
    long long generations = 0;
    bool solved = false;
};

// Called whenever the best conflict count in the population changes.
using GeneticProgress = std::function<void(long long generation, long long conflicts)>;

// Evolves a population of boards encoded as permutations (each column used
// exactly once), so only diagonal conflicts have to be bred out. Each
// generation the fittest `survival_rate` fraction survive (all but the very
// best are mutated) and the rest are replaced by mutated children of random
// survivors, bred with partially mapped crossover (PMX). The best board is
// carried over unchanged, so the best conflict count never increases.
// Throws std::invalid_argument for n < 1 or
// out-of-range parameters. For n = 2 or 3, which have no solution, returns
// immediately with solved == false.
GeneticResult solve_genetic(int n, const GeneticParams& params, std::uint32_t seed,
                            const GeneticProgress& on_progress = nullptr);

}  // namespace nqueens
