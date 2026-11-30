# N-Queens

Solves the [N-Queens problem](http://en.wikipedia.org/wiki/Eight_queens_puzzle) using various methods.

Methods:
* [Backtracking](http://en.wikipedia.org/wiki/Backtracking)
* [Genetic algorithm](http://en.wikipedia.org/wiki/Genetic_algorithm)
* [Minimum-conflicts heuristic](https://en.wikipedia.org/wiki/Min-conflicts_algorithm)
* [Direct construction](https://en.wikipedia.org/wiki/Eight_queens_puzzle#Existence_of_solutions) (no search)

## Compile It

Requires a C++17 compiler. Build with either `make` or CMake.

### Make (GCC or Clang)

```
make            # builds ./nqueens
make test       # unit tests + command-line tests
make sanitize   # unit tests under AddressSanitizer/UBSan
make clean
```

### CMake (3.21+ for presets; also works with MSVC and IDEs)

```
cmake --preset release           # or: debug, sanitize
cmake --build --preset release
ctest --preset release           # unit tests + command-line tests
```

The program ends up in `build/<preset>/nqueens` and `compile_commands.json` is generated there for clangd. Without presets: `cmake -B build/release && cmake --build build/release`. Options: `NQUEENS_BUILD_TESTS` (on), `NQUEENS_WARNINGS_AS_ERRORS`, `NQUEENS_SANITIZE`. `cmake --install build/release --prefix <dir>` installs `nqueens`. The command-line tests need bash and are skipped on Windows.

## Run It

```
nqueens <method> [N] [options]
```

N defaults to 8. Run `nqueens --help` for every option.

| Method | What it does | Options |
|---|---|---|
| `backtrack` | depth-first search, first solution in lexicographic order | |
| `genetic` | genetic algorithm | `--seed`, `--population`, `--survival`, `--mutation`, `--max-generations` |
| `minconflicts` | min-conflicts local search | `--seed`, `--max-steps` |
| `construct` | explicit formula, no search | |
| `all` | runs every method on the same N and prints a timing table | `--seed` |

```
$ ./nqueens minconflicts 1000000
$ ./nqueens genetic 100 --population 2000 --mutation 0.02 --seed 7
$ ./nqueens all 28 --seed 1
Method        Result    Time        Details
backtrack     solved    153.00 ms   84175966 steps
genetic       solved    4.43 ms     29 generations
minconflicts  solved    37.92 us    385 steps
construct     solved    0.75 us     no search
```

* Genetic defaults: population `max(512, min(N², 10240))`, survival rate `0.05`, mutation rate `1/N` (one row swap per mutation).
* The randomized methods print the seed they used. Pass it back with `--seed` to reproduce a run on the same platform.
* `all` skips backtracking above N = 30 and the genetic algorithm above N = 1000, and caps the genetic algorithm at 10,000 generations.
* Boards are drawn for N ≤ 20.
* Exit codes: `0` solved, `1` bad arguments, `2` no solution exists (N = 2 or 3), `3` gave up because a `--max-*` limit was reached.

## Layout

```
src/     solver library (board utilities, backtracking, genetic, min-conflicts, construction, CLI parsing)
apps/    the nqueens command-line program
tests/   unit tests (tests.cpp) and command-line tests (cli_test.sh)
```

## Thoughts

Each method has various limits to the input.

**Backtracking** places queens row by row and tracks occupied columns and diagonals, so each check is constant time. It returns the lexicographically first solution. The search is still exponential: N = 30 takes a few seconds, and some larger sizes take far longer than their neighbours.

**The genetic algorithm** is interesting to play with because of its parameters. Each board is a permutation (every column used once), so only diagonal conflicts have to be bred out. Mutation swaps two rows. Children come from partially mapped crossover (PMX), which keeps most columns in the row a parent had them in. That matters because a queen's conflicts depend on its exact position. An order-based crossover made results much worse. Each generation, the fittest boards survive and breed the rest of the population. The single best board is never mutated, so progress is never lost. The other survivors are mutated so the population doesn't collapse onto one local optimum. 500 queens takes a couple of seconds, and 1000 takes a few more.

**The minimum-conflict method** is by far the most robust of the search methods. Two big factors are key to its success. First, a decent board initialization is required. Each row takes an unused column, choosing the one with the fewest diagonal attacks out of up to 32 random candidates. That runs in O(n), and the board starts with no column conflicts and only a handful of diagonal ones. Second, it tracks the queen counts on every column and diagonal, the total conflict count, and a list of attacked queens, and updates them with each move. Each step picks a random attacked queen and moves it to its least-attacked column in O(n). 50000 queens takes under a tenth of a second, and a million takes a few seconds.

**Direct construction** isn't a search at all. A known formula (Hoffman, Loessi and Moore, 1969) writes down a solution for any N ≥ 4 in O(n): list the even columns, then the odd ones, with small fixes when N mod 6 is 2 or 3. It builds ten million queens in a fraction of a second. It only ever gives one particular solution per N, which is what makes the search methods interesting.
