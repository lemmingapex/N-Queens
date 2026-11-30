#include "genetic.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace nqueens {

namespace {

struct Individual {
    Board genes;  // always a permutation of 0..n-1
    long long conflicts = 0;
};

}  // namespace

GeneticParams default_genetic_params(int n) {
    GeneticParams params;
    const long long squares = static_cast<long long>(n) * n;
    params.population_size = static_cast<int>(std::clamp<long long>(squares, 512, 10240));
    params.survival_rate = 0.05;
    params.mutation_rate = n > 0 ? 1.0 / n : 1.0;
    return params;
}

GeneticResult solve_genetic(int n, const GeneticParams& params, std::uint32_t seed,
                            const GeneticProgress& on_progress) {
    if (n < 1) {
        throw std::invalid_argument("n must be at least 1");
    }
    if (params.population_size < 2) {
        throw std::invalid_argument("population size must be at least 2");
    }
    if (!(params.survival_rate > 0.0 && params.survival_rate < 1.0)) {
        throw std::invalid_argument("survival rate must be between 0 and 1 (exclusive)");
    }
    if (!(params.mutation_rate >= 0.0 && params.mutation_rate <= 1.0)) {
        throw std::invalid_argument("mutation rate must be between 0 and 1");
    }

    GeneticResult result;
    if (!has_solution(n)) {
        return result;
    }

    std::mt19937 rng(seed);

    const int popSize = params.population_size;
    const int survivors = std::clamp(static_cast<int>(std::floor(popSize * params.survival_rate)), 1,
                                     popSize - 1);
    int swaps = static_cast<int>(std::floor(params.mutation_rate * n));
    if (params.mutation_rate > 0.0) {
        swaps = std::max(swaps, 1);
    }

    // Every board is a random permutation, so no two queens ever share a
    // column; only diagonal conflicts remain to be bred out.
    std::vector<Individual> population(popSize);
    for (Individual& individual : population) {
        individual.genes.resize(n);
        std::iota(individual.genes.begin(), individual.genes.end(), 0);
        std::shuffle(individual.genes.begin(), individual.genes.end(), rng);
        individual.conflicts = count_conflicts(individual.genes);
    }

    std::uniform_int_distribution<int> randomSurvivor(0, survivors - 1);
    std::uniform_int_distribution<int> randomRow(0, n - 1);
    std::vector<int> rowOf(n);  // scratch for crossover: column -> row in child

    // Swapping two rows keeps the board a permutation.
    auto mutate = [&](Board& genes) {
        for (int m = 0; m < swaps; ++m) {
            std::swap(genes[randomRow(rng)], genes[randomRow(rng)]);
        }
    };

    // Partially mapped crossover (swap form): start from the mother, then for
    // each row in a random slice [a, b), swap the father's column for that row
    // into place. Fitness depends on which row holds which column, and this
    // keeps most columns in the row either parent had them, unlike
    // order-based crossovers.
    auto crossover = [&](const Board& mother, const Board& father, Board& child) {
        int a = randomRow(rng);
        int b = randomRow(rng);
        if (a > b) std::swap(a, b);
        ++b;

        child = mother;
        for (int row = 0; row < n; ++row) rowOf[child[row]] = row;
        for (int row = a; row < b; ++row) {
            const int want = father[row];
            const int from = rowOf[want];
            if (from == row) continue;
            const int displaced = child[row];
            child[row] = want;
            child[from] = displaced;
            rowOf[want] = row;
            rowOf[displaced] = from;
        }
    };

    long long lastReported = -1;
    auto byFitness = [](const Individual& a, const Individual& b) {
        return a.conflicts < b.conflicts;
    };

    for (long long generation = 0;; ++generation) {
        // Only the survivors need to be ordered; the rest are overwritten.
        std::partial_sort(population.begin(), population.begin() + survivors, population.end(),
                          byFitness);

        const Individual& best = population.front();
        if (best.conflicts != lastReported) {
            lastReported = best.conflicts;
            if (on_progress) {
                on_progress(generation, best.conflicts);
            }
        }

        result.generations = generation;
        if (best.conflicts == 0 ||
            (params.max_generations >= 0 && generation >= params.max_generations)) {
            break;
        }

        // The single best board is kept untouched so progress is never lost.
        // The other survivors are mutated too: freezing them all makes the
        // population collapse into copies of one local optimum.
        for (int i = 1; i < survivors; ++i) {
            mutate(population[i].genes);
            population[i].conflicts = count_conflicts(population[i].genes);
        }

        // Everyone else is replaced by a mutated child of two random survivors.
        for (int i = survivors; i < popSize; ++i) {
            const Board& mother = population[randomSurvivor(rng)].genes;
            const Board& father = population[randomSurvivor(rng)].genes;
            Board& child = population[i].genes;
            crossover(mother, father, child);
            mutate(child);
            population[i].conflicts = count_conflicts(child);
        }
    }

    result.best = population.front().genes;
    result.conflicts = population.front().conflicts;
    result.solved = result.conflicts == 0;
    return result;
}

}  // namespace nqueens
