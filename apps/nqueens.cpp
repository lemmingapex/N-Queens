// nqueens: one command-line front end for every solver.
//
//   nqueens <method> [N] [options]
//
// Each method is an entry in the table returned by methods(); adding a solver
// means writing one run function and one table row.

#include <chrono>
#include <climits>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "backtrack.hpp"
#include "board.hpp"
#include "cli.hpp"
#include "construct.hpp"
#include "genetic.hpp"
#include "min_conflicts.hpp"

using namespace nqueens;

namespace {

constexpr int kDefaultQueens = 8;
constexpr int kMaxQueens = 10'000'000;
constexpr int kPrintLimit = 20;                   // boards are drawn up to this size
constexpr long long kAllMaxGenerations = 10'000;  // keeps `all` from running forever

enum ExitCode { kSolved = 0, kUsage = 1, kNoSolution = 2, kGaveUp = 3 };

struct Options {
    int n = kDefaultQueens;
    std::uint32_t seed = 0;
    GeneticParams genetic;
    long long maxSteps = -1;
};

struct Outcome {
    Board board;
    bool solved = false;
    std::string details;  // e.g. "1234 steps"
};

using Runner = Outcome (*)(const Options&, bool verbose);

struct Method {
    const char* name;
    const char* summary;
    std::set<std::string> options;  // options that apply to this method
    Runner run;
    int allLimit;  // largest N the `all` command runs this method for
};

Outcome runBacktrack(const Options& o, bool) {
    Outcome out;
    if (const auto result = solve_backtrack(o.n)) {
        out.board = result->board;
        out.solved = true;
        out.details = std::to_string(result->steps) + " steps";
    }
    return out;
}

Outcome runGenetic(const Options& o, bool verbose) {
    GeneticProgress progress;
    if (verbose) {
        progress = [](long long generation, long long conflicts) {
            std::cout << "Generation " << generation << ": " << conflicts << " conflicts\n";
        };
    }
    const GeneticResult result = solve_genetic(o.n, o.genetic, o.seed, progress);
    return {result.best, result.solved, std::to_string(result.generations) + " generations"};
}

Outcome runMinConflicts(const Options& o, bool verbose) {
    MinConflictsSolver solver(o.n, o.seed);
    if (verbose) {
        std::cout << "Initial conflicts: " << solver.conflicts() << "\n";
    }
    solver.solve(o.maxSteps);
    return {solver.board(), solver.solved(), std::to_string(solver.steps()) + " steps"};
}

Outcome runConstruct(const Options& o, bool) {
    Outcome out;
    if (auto board = construct_solution(o.n)) {
        out.board = std::move(*board);
        out.solved = true;
        out.details = "no search";
    }
    return out;
}

const std::vector<Method>& methods() {
    static const std::vector<Method> table = {
        {"backtrack", "depth-first search; exponential, practical up to N ~ 30", {}, runBacktrack, 30},
        {"genetic", "genetic algorithm; practical up to N ~ 1000",
         {"seed", "population", "survival", "mutation", "max-generations"}, runGenetic, 1000},
        {"minconflicts", "min-conflicts local search; handles millions of queens",
         {"seed", "max-steps"}, runMinConflicts, kMaxQueens},
        {"construct", "explicit formula, no search; any N", {}, runConstruct, kMaxQueens},
    };
    return table;
}

const Method* findMethod(const std::string& name) {
    for (const Method& method : methods()) {
        if (name == method.name) return &method;
    }
    return nullptr;
}

const std::set<std::string> kAllOptions = {"seed"};

void usage(std::ostream& out) {
    out << "Usage: nqueens <method> [N] [options]\n"
           "\n"
           "Solves the N-Queens problem. N defaults to " << kDefaultQueens << ".\n"
           "\n"
           "Methods:\n";
    for (const Method& method : methods()) {
        out << "  " << std::left << std::setw(14) << method.name << method.summary << "\n";
    }
    out << "  " << std::left << std::setw(14) << "all"
        << "run every method on the same N and compare times\n"
           "\n"
           "Options:\n"
           "  --seed N              random seed (genetic, minconflicts, all); printed if omitted\n"
           "  --population N        genetic: boards per generation\n"
           "                        (default max(512, min(N*N, 10240)))\n"
           "  --survival R          genetic: fraction that survives each generation,\n"
           "                        0 < R < 1 (default 0.05)\n"
           "  --mutation R          genetic: row swaps per mutation as a fraction of N,\n"
           "                        0 <= R <= 1 (default 1/N, i.e. one swap)\n"
           "  --max-generations N   genetic: give up after N generations (default: no limit)\n"
           "  --max-steps N         minconflicts: give up after N steps (default: no limit)\n"
           "  -h, --help            show this help\n"
           "\n"
           "Boards are drawn for N <= " << kPrintLimit << ".\n"
           "Exit codes: 0 solved, 1 bad arguments, 2 no solution exists (N = 2 or 3),\n"
           "3 gave up (a --max-* limit was reached).\n";
}

std::string formatDuration(double seconds) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    if (seconds < 1e-3) {
        out << seconds * 1e6 << " us";
    } else if (seconds < 1.0) {
        out << seconds * 1e3 << " ms";
    } else {
        out << seconds << " s";
    }
    return out.str();
}

template <typename F>
double timeIt(F&& f) {
    const auto start = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

int runOne(const Method& method, const Options& opts) {
    std::cout << "Method: " << method.name << "\n"
              << "Number of queens: " << opts.n << "\n";
    if (method.options.count("seed")) {
        std::cout << "Seed: " << opts.seed << "\n";
    }
    if (method.run == runGenetic) {
        std::cout << "Population size: " << opts.genetic.population_size << "\n"
                  << "Survival rate: " << opts.genetic.survival_rate << "\n"
                  << "Mutation rate: " << opts.genetic.mutation_rate << "\n";
    }
    std::cout << "\n";

    Outcome out;
    const double seconds = timeIt([&] { out = method.run(opts, true); });

    if (opts.n <= kPrintLimit && !out.board.empty()) {
        std::cout << "\n" << render(out.board);
    }
    std::cout << "Conflicts: " << count_conflicts(out.board) << "\n"
              << (out.solved ? "Solved" : "Gave up") << " in " << formatDuration(seconds) << " ("
              << out.details << ")\n";
    return out.solved ? kSolved : kGaveUp;
}

int runAll(const Options& opts) {
    std::cout << "Number of queens: " << opts.n << "\n"
              << "Seed: " << opts.seed << "\n\n";

    auto row = [](const std::string& name, const std::string& result, const std::string& time,
                  const std::string& details) {
        std::cout << std::left << std::setw(14) << name << std::setw(10) << result << std::setw(12)
                  << time << details << "\n";
    };
    row("Method", "Result", "Time", "Details");

    bool allSolved = true;
    for (const Method& method : methods()) {
        if (opts.n > method.allLimit) {
            row(method.name, "skipped", "-",
                "N > " + std::to_string(method.allLimit) + "; run it on its own to try");
            continue;
        }
        Options o = opts;
        if (o.genetic.max_generations < 0) {
            o.genetic.max_generations = kAllMaxGenerations;
        }
        Outcome out;
        const double seconds = timeIt([&] { out = method.run(o, false); });
        // Double-check every claimed solution independently.
        const bool solved = out.solved && is_valid_solution(out.board);
        allSolved = allSolved && solved;
        row(method.name, solved ? "solved" : "gave up", formatDuration(seconds), out.details);
    }
    return allSolved ? kSolved : kGaveUp;
}

// Fills `opts` from the parsed arguments. Throws cli::UsageError.
Options parseOptions(const cli::Args& args, const std::set<std::string>& allowed,
                     const std::string& command) {
    for (const auto& option : args.options) {
        if (!allowed.count(option.first)) {
            throw cli::UsageError("--" + option.first + " does not apply to " + command);
        }
    }
    if (args.positional.size() > 1) {
        throw cli::UsageError("too many arguments");
    }

    Options opts;
    if (!args.positional.empty()) {
        opts.n = static_cast<int>(cli::parse_int(args.positional[0], "number of queens", 1, kMaxQueens));
    }

    opts.genetic = default_genetic_params(opts.n);
    if (args.has("population")) {
        opts.genetic.population_size =
            static_cast<int>(cli::parse_int(args.get("population"), "population", 2, kMaxQueens));
    }
    if (args.has("survival")) {
        opts.genetic.survival_rate = cli::parse_double(args.get("survival"), "survival rate");
        if (!(opts.genetic.survival_rate > 0.0 && opts.genetic.survival_rate < 1.0)) {
            throw cli::UsageError("survival rate must be greater than 0 and less than 1");
        }
    }
    if (args.has("mutation")) {
        opts.genetic.mutation_rate = cli::parse_double(args.get("mutation"), "mutation rate");
        if (!(opts.genetic.mutation_rate >= 0.0 && opts.genetic.mutation_rate <= 1.0)) {
            throw cli::UsageError("mutation rate must be between 0 and 1");
        }
    }
    if (args.has("max-generations")) {
        opts.genetic.max_generations =
            cli::parse_int(args.get("max-generations"), "max generations", 0, LLONG_MAX);
    }
    if (args.has("max-steps")) {
        opts.maxSteps = cli::parse_int(args.get("max-steps"), "max steps", 0, LLONG_MAX);
    }

    std::optional<std::uint32_t> seed;
    if (args.has("seed")) {
        seed = static_cast<std::uint32_t>(cli::parse_int(
            args.get("seed"), "seed", 0, std::numeric_limits<std::uint32_t>::max()));
    }
    opts.seed = cli::resolve_seed(seed);
    return opts;
}

std::set<std::string> everyOptionName() {
    std::set<std::string> names = kAllOptions;
    for (const Method& method : methods()) {
        names.insert(method.options.begin(), method.options.end());
    }
    return names;
}

}  // namespace

int main(int argc, const char* argv[]) {
    if (argc < 2) {
        usage(std::cerr);
        return kUsage;
    }
    const std::string command = argv[1];
    if (command == "-h" || command == "--help" || command == "help") {
        usage(std::cout);
        return kSolved;
    }

    const Method* method = findMethod(command);
    const bool all = command == "all";

    Options opts;
    try {
        if (!method && !all) {
            throw cli::UsageError("unknown method '" + command + "'");
        }
        // Parse every known option so a misplaced one gets "does not apply"
        // rather than "unknown option".
        const cli::Args args =
            cli::parse_args(std::vector<std::string>(argv + 2, argv + argc), everyOptionName());
        if (args.help) {
            usage(std::cout);
            return kSolved;
        }
        opts = parseOptions(args, all ? kAllOptions : method->options, command);
    } catch (const cli::UsageError& e) {
        std::cerr << "Error: " << e.what() << "\nRun 'nqueens --help' for usage.\n";
        return kUsage;
    }

    if (!has_solution(opts.n)) {
        std::cerr << "No solutions exist for " << opts.n << " queens.\n";
        return kNoSolution;
    }

    return all ? runAll(opts) : runOne(*method, opts);
}
