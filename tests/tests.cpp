// Unit tests for the N-Queens library. Dependency-free: run `make test`.

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "backtrack.hpp"
#include "board.hpp"
#include "cli.hpp"
#include "construct.hpp"
#include "genetic.hpp"
#include "min_conflicts.hpp"

using namespace nqueens;

// ---------------------------------------------------------------------------
// Minimal test harness

namespace {

struct TestCase {
    const char* name;
    std::function<void()> body;
};

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Register {
    Register(const char* name, std::function<void()> body) {
        registry().push_back({name, std::move(body)});
    }
};

struct Failure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

[[noreturn]] void fail(const char* file, int line, const std::string& message) {
    std::ostringstream out;
    out << file << ":" << line << ": " << message;
    throw Failure(out.str());
}

}  // namespace

#define TEST(name)                                     \
    static void name();                                \
    static const Register register_##name(#name, name); \
    static void name()

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) fail(__FILE__, __LINE__, "CHECK(" #cond ")"); \
    } while (0)

#define CHECK_EQ(a, b)                                                               \
    do {                                                                             \
        const auto& va_ = (a);                                                       \
        const auto& vb_ = (b);                                                       \
        if (!(va_ == vb_)) {                                                         \
            std::ostringstream msg_;                                                 \
            msg_ << "CHECK_EQ(" #a ", " #b "): " << va_ << " != " << vb_;            \
            fail(__FILE__, __LINE__, msg_.str());                                    \
        }                                                                            \
    } while (0)

#define CHECK_THROWS(expr, type)                                               \
    do {                                                                       \
        bool threw_ = false;                                                   \
        try {                                                                  \
            (void)(expr);                                                      \
        } catch (const type&) {                                                \
            threw_ = true;                                                     \
        }                                                                      \
        if (!threw_) fail(__FILE__, __LINE__, "expected " #type " from " #expr); \
    } while (0)

namespace {

// Brute-force oracle: lexicographically first permutation with no
// diagonal conflicts. Independent of the library's conflict counting.
std::optional<Board> first_solution_brute_force(int n) {
    Board perm(n);
    std::iota(perm.begin(), perm.end(), 0);
    do {
        bool ok = true;
        for (int a = 0; a < n && ok; ++a) {
            for (int b = a + 1; b < n && ok; ++b) {
                if (std::abs(perm[a] - perm[b]) == b - a) ok = false;
            }
        }
        if (ok) return perm;
    } while (std::next_permutation(perm.begin(), perm.end()));
    return std::nullopt;
}

// O(n^2) pairwise conflict count, used to cross-check count_conflicts.
long long naive_conflicts(const Board& b) {
    long long conflicts = 0;
    const int n = static_cast<int>(b.size());
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (b[i] == b[j] || std::abs(b[i] - b[j]) == j - i) ++conflicts;
        }
    }
    return conflicts;
}

}  // namespace

// ---------------------------------------------------------------------------
// Board utilities

TEST(has_solution_matches_known_values) {
    CHECK(!has_solution(0));
    CHECK(has_solution(1));
    CHECK(!has_solution(2));
    CHECK(!has_solution(3));
    for (int n = 4; n <= 100; ++n) CHECK(has_solution(n));
}

TEST(count_conflicts_known_boards) {
    CHECK_EQ(count_conflicts({}), 0LL);
    CHECK_EQ(count_conflicts({0}), 0LL);
    CHECK_EQ(count_conflicts({0, 0, 0, 0}), 6LL);        // one column, C(4,2)
    CHECK_EQ(count_conflicts({0, 1, 2, 3}), 6LL);        // main diagonal
    CHECK_EQ(count_conflicts({3, 2, 1, 0}), 6LL);        // anti-diagonal
    CHECK_EQ(count_conflicts({1, 3, 0, 2}), 0LL);        // 4-queens solution
    CHECK_EQ(count_conflicts({0, 4, 7, 5, 2, 6, 1, 3}), 0LL);
    CHECK_EQ(count_conflicts({0, 2, 4, 1, 3}), 0LL);
}

TEST(count_conflicts_matches_naive_on_random_boards) {
    std::mt19937 rng(12345);
    for (int trial = 0; trial < 500; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 30);
        Board b(n);
        for (int& c : b) c = static_cast<int>(rng() % n);
        CHECK_EQ(count_conflicts(b), naive_conflicts(b));
    }
}

TEST(count_conflicts_rejects_out_of_range) {
    CHECK_THROWS(count_conflicts({0, 4, 1, 2}), std::invalid_argument);
    CHECK_THROWS(count_conflicts({0, -1, 1, 2}), std::invalid_argument);
}

TEST(is_valid_solution_checks_everything) {
    CHECK(is_valid_solution({0}));
    CHECK(is_valid_solution({1, 3, 0, 2}));
    CHECK(!is_valid_solution({}));
    CHECK(!is_valid_solution({1, 3, 0, 1}));   // conflict
    CHECK(!is_valid_solution({1, 3, 0, 4}));   // out of range
    CHECK(!is_valid_solution({1, 3, 0, -1}));  // empty row
}

TEST(render_draws_one_line_per_row) {
    CHECK_EQ(render({1, 3, 0, 2}), std::string("| |Q| | |\n"
                                               "| | | |Q|\n"
                                               "|Q| | | |\n"
                                               "| | |Q| |\n"));
    CHECK_EQ(render({}), std::string());
}

// ---------------------------------------------------------------------------
// Backtracking

TEST(backtrack_rejects_invalid_n) {
    CHECK_THROWS(solve_backtrack(0), std::invalid_argument);
    CHECK_THROWS(solve_backtrack(-5), std::invalid_argument);
}

TEST(backtrack_reports_no_solution_for_2_and_3) {
    CHECK(!solve_backtrack(2).has_value());
    CHECK(!solve_backtrack(3).has_value());
}

TEST(backtrack_finds_lexicographically_first_solution) {
    for (int n = 1; n <= 9; ++n) {
        const auto expected = first_solution_brute_force(n);
        const auto actual = solve_backtrack(n);
        CHECK_EQ(actual.has_value(), expected.has_value());
        if (actual) {
            CHECK(actual->board == *expected);
            CHECK(actual->steps > 0);
        }
    }
}

TEST(backtrack_known_8_queens_answer) {
    const auto result = solve_backtrack(8);
    CHECK(result.has_value());
    CHECK(result->board == Board({0, 4, 7, 5, 2, 6, 1, 3}));
}

TEST(backtrack_solves_larger_boards) {
    for (int n : {10, 15, 20, 25}) {
        const auto result = solve_backtrack(n);
        CHECK(result.has_value());
        CHECK(is_valid_solution(result->board));
    }
}

// ---------------------------------------------------------------------------
// Genetic

TEST(genetic_default_params_are_valid) {
    const GeneticParams small = default_genetic_params(8);
    CHECK_EQ(small.population_size, 512);
    const GeneticParams mid = default_genetic_params(50);
    CHECK_EQ(mid.population_size, 2500);
    const GeneticParams big = default_genetic_params(1000);
    CHECK_EQ(big.population_size, 10240);
    CHECK(big.mutation_rate > 0.0 && big.mutation_rate <= 1.0);
}

TEST(genetic_rejects_invalid_params) {
    GeneticParams p = default_genetic_params(8);
    CHECK_THROWS(solve_genetic(0, p, 1), std::invalid_argument);

    p.survival_rate = 0.0;  // used to divide by zero
    CHECK_THROWS(solve_genetic(8, p, 1), std::invalid_argument);
    p.survival_rate = 1.0;  // used to loop forever
    CHECK_THROWS(solve_genetic(8, p, 1), std::invalid_argument);

    p = default_genetic_params(8);
    p.mutation_rate = 1.5;
    CHECK_THROWS(solve_genetic(8, p, 1), std::invalid_argument);

    p = default_genetic_params(8);
    p.population_size = 1;
    CHECK_THROWS(solve_genetic(8, p, 1), std::invalid_argument);
}

TEST(genetic_trivial_and_impossible_boards) {
    const GeneticResult one = solve_genetic(1, default_genetic_params(1), 7);
    CHECK(one.solved);
    CHECK(one.best == Board({0}));

    for (int n : {2, 3}) {
        const GeneticResult r = solve_genetic(n, default_genetic_params(n), 7);
        CHECK(!r.solved);
    }
}

TEST(genetic_solves_small_boards) {
    for (int n : {4, 5, 6, 8, 10}) {
        GeneticParams p = default_genetic_params(n);
        p.max_generations = 20000;
        const GeneticResult r = solve_genetic(n, p, 42);
        CHECK(r.solved);
        CHECK(is_valid_solution(r.best));
        CHECK_EQ(r.conflicts, 0LL);
    }
}

TEST(genetic_large_n_does_not_corrupt_memory) {
    // N >= 128 used to overflow a `char` and index out of bounds.
    GeneticParams p = default_genetic_params(150);
    p.population_size = 64;
    p.max_generations = 5;
    const GeneticResult r = solve_genetic(150, p, 3);
    CHECK_EQ(static_cast<int>(r.best.size()), 150);
    CHECK_EQ(r.conflicts, count_conflicts(r.best));
    CHECK_EQ(r.generations, 5LL);
}

TEST(genetic_boards_stay_permutations) {
    for (int n : {5, 17, 64}) {
        GeneticParams p = default_genetic_params(n);
        p.population_size = 40;
        p.mutation_rate = 0.3;  // several swaps per board
        p.max_generations = 25;
        const GeneticResult r = solve_genetic(n, p, 13);
        Board sorted = r.best;
        std::sort(sorted.begin(), sorted.end());
        Board identity(n);
        std::iota(identity.begin(), identity.end(), 0);
        CHECK(sorted == identity);
    }
}

TEST(genetic_solves_mid_size_board) {
    GeneticParams p = default_genetic_params(100);
    p.max_generations = 3000;
    const GeneticResult r = solve_genetic(100, p, 5);
    CHECK(r.solved);
    CHECK(is_valid_solution(r.best));
}

TEST(genetic_best_never_gets_worse) {
    GeneticParams p = default_genetic_params(30);
    p.max_generations = 300;
    std::vector<long long> history;
    const GeneticResult r = solve_genetic(
        30, p, 99, [&](long long, long long conflicts) { history.push_back(conflicts); });
    CHECK(!history.empty());
    for (size_t i = 1; i < history.size(); ++i) CHECK(history[i] < history[i - 1]);
    CHECK_EQ(r.conflicts, history.back());
}

TEST(genetic_is_deterministic_for_a_seed) {
    GeneticParams p = default_genetic_params(12);
    p.max_generations = 50;
    const GeneticResult a = solve_genetic(12, p, 2024);
    const GeneticResult b = solve_genetic(12, p, 2024);
    CHECK(a.best == b.best);
    CHECK_EQ(a.generations, b.generations);
}

TEST(genetic_respects_max_generations) {
    GeneticParams p = default_genetic_params(60);
    p.population_size = 16;
    p.max_generations = 3;
    const GeneticResult r = solve_genetic(60, p, 1);
    CHECK(r.generations <= 3);
}

// ---------------------------------------------------------------------------
// Min-conflicts

TEST(min_conflicts_rejects_invalid_n) {
    CHECK_THROWS(MinConflictsSolver(0, 1), std::invalid_argument);
}

TEST(min_conflicts_initial_board_is_tracked_correctly) {
    for (int n : {1, 2, 3, 4, 7, 50, 200}) {
        MinConflictsSolver s(n, 5);
        CHECK_EQ(static_cast<int>(s.board().size()), n);
        CHECK_EQ(s.conflicts(), count_conflicts(s.board()));
        CHECK_EQ(s.steps(), 0LL);
    }
}

TEST(min_conflicts_initial_board_has_no_column_conflicts) {
    for (int n : {1, 4, 10, 33, 1000}) {
        MinConflictsSolver s(n, 8);
        Board sorted = s.board();
        std::sort(sorted.begin(), sorted.end());
        Board identity(n);
        std::iota(identity.begin(), identity.end(), 0);
        CHECK(sorted == identity);
    }
}

TEST(min_conflicts_solves_large_board) {
    MinConflictsSolver s(100'000, 21);
    CHECK(s.solve());
    CHECK(is_valid_solution(s.board()));
}

TEST(min_conflicts_incremental_count_stays_exact) {
    // Exercises plenty of moves and random restarts.
    for (std::uint32_t seed = 0; seed < 20; ++seed) {
        MinConflictsSolver s(40, seed);
        for (int i = 0; i < 500 && !s.solved(); ++i) {
            s.step();
            CHECK_EQ(s.conflicts(), count_conflicts(s.board()));
        }
    }
}

TEST(min_conflicts_solves_many_sizes) {
    for (int n : {1, 4, 5, 8, 16, 50, 100, 1000, 5000}) {
        MinConflictsSolver s(n, 11);
        CHECK(s.solve(10'000'000));
        CHECK(is_valid_solution(s.board()));
    }
}

TEST(min_conflicts_respects_step_limit_on_unsolvable_board) {
    MinConflictsSolver s(3, 1);
    CHECK(!s.solve(100));
    CHECK_EQ(s.steps(), 100LL);
    CHECK_EQ(s.conflicts(), count_conflicts(s.board()));
}

TEST(min_conflicts_is_deterministic_for_a_seed) {
    MinConflictsSolver a(300, 77), b(300, 77);
    a.solve();
    b.solve();
    CHECK(a.board() == b.board());
    CHECK_EQ(a.steps(), b.steps());
}

// ---------------------------------------------------------------------------
// Direct construction

TEST(construct_rejects_invalid_n) {
    CHECK_THROWS(construct_solution(0), std::invalid_argument);
    CHECK_THROWS(construct_solution(-1), std::invalid_argument);
}

TEST(construct_reports_no_solution_for_2_and_3) {
    CHECK(!construct_solution(2).has_value());
    CHECK(!construct_solution(3).has_value());
}

TEST(construct_known_8_queens_answer) {
    // Evens 2,4,6,8 then odds patched for n % 6 == 2: 3,1,7,5 (1-based).
    const auto board = construct_solution(8);
    CHECK(board.has_value());
    CHECK(*board == Board({1, 3, 5, 7, 2, 0, 6, 4}));
}

TEST(construct_is_valid_for_every_n_up_to_5000) {
    // Covers every n % 6 case many times over.
    for (int n = 1; n <= 5000; ++n) {
        if (!has_solution(n)) continue;
        const auto board = construct_solution(n);
        if (!board || !is_valid_solution(*board)) {
            fail(__FILE__, __LINE__, "invalid construction for n = " + std::to_string(n));
        }
    }
}

TEST(construct_handles_large_boards) {
    for (int n : {1'000'000, 1'000'002, 1'000'003}) {  // n % 6 == 4, 0, 1
        const auto board = construct_solution(n);
        CHECK(board.has_value());
        CHECK(is_valid_solution(*board));
    }
}

// ---------------------------------------------------------------------------
// CLI parsing

namespace {

cli::Args parse(const std::vector<std::string>& argv) {
    return cli::parse_args(argv, {"seed", "population"});
}

}  // namespace

TEST(cli_parse_int_is_strict) {
    CHECK_EQ(cli::parse_int("8", "n", 1, 100), 8LL);
    CHECK_THROWS(cli::parse_int("abc", "n", 1, 100), cli::UsageError);
    CHECK_THROWS(cli::parse_int("8x", "n", 1, 100), cli::UsageError);
    CHECK_THROWS(cli::parse_int("", "n", 1, 100), cli::UsageError);
    CHECK_THROWS(cli::parse_int("0", "n", 1, 100), cli::UsageError);
    CHECK_THROWS(cli::parse_int("101", "n", 1, 100), cli::UsageError);
    CHECK_THROWS(cli::parse_int("99999999999999999999999", "n", 1, 100), cli::UsageError);
}

TEST(cli_parse_double_is_strict) {
    CHECK_EQ(cli::parse_double("0.25", "r"), 0.25);
    CHECK_EQ(cli::parse_double(".5", "r"), 0.5);
    CHECK_THROWS(cli::parse_double("0.2.5", "r"), cli::UsageError);
    CHECK_THROWS(cli::parse_double("nan", "r"), cli::UsageError);
    CHECK_THROWS(cli::parse_double("", "r"), cli::UsageError);
}

TEST(cli_parse_args_handles_options_and_positionals) {
    const cli::Args a = parse({"12"});
    CHECK_EQ(a.positional.size(), size_t{1});
    CHECK(!a.has("seed"));

    const cli::Args b = parse({"--seed", "5", "12", "--population=300", ".5", "-1"});
    CHECK_EQ(b.get("seed"), std::string("5"));
    CHECK_EQ(b.get("population"), std::string("300"));
    CHECK_EQ(b.positional.size(), size_t{3});  // ".5" and "-1" are values, not flags

    const cli::Args c = parse({"--seed="});
    CHECK_EQ(c.get("seed"), std::string(""));  // value checked later by parse_int

    CHECK(parse({"-h"}).help);
    CHECK(parse({"--help"}).help);
    CHECK(parse({}).positional.empty());
}

TEST(cli_parse_args_rejects_bad_options) {
    CHECK_THROWS(parse({"--seed"}), cli::UsageError);                  // missing value
    CHECK_THROWS(parse({"--bogus"}), cli::UsageError);                 // unknown
    CHECK_THROWS(parse({"--bogus=1"}), cli::UsageError);
    CHECK_THROWS(parse({"-x"}), cli::UsageError);                      // short options
    CHECK_THROWS(parse({"--seed", "1", "--seed=2"}), cli::UsageError);  // repeated
}

TEST(cli_resolve_seed_prefers_explicit_value) {
    CHECK_EQ(cli::resolve_seed(std::optional<std::uint32_t>(17)), 17u);
}

// ---------------------------------------------------------------------------

int main(int argc, char* argv[]) {
    const std::string filter = argc > 1 ? argv[1] : "";
    int passed = 0, failed = 0;
    for (const TestCase& test : registry()) {
        if (!filter.empty() && std::string(test.name).find(filter) == std::string::npos) continue;
        try {
            test.body();
            ++passed;
            std::cout << "[ PASS ] " << test.name << "\n";
        } catch (const Failure& f) {
            ++failed;
            std::cout << "[ FAIL ] " << test.name << "\n         " << f.what() << "\n";
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "[ FAIL ] " << test.name << "\n         unexpected exception: " << e.what()
                      << "\n";
        }
    }
    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
