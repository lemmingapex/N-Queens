#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace nqueens::cli {

// Thrown for malformed command lines; the message is shown to the user.
struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Args {
    std::vector<std::string> positional;
    // Option name without the leading dashes -> value, e.g. {"seed", "5"}.
    std::map<std::string, std::string> options;
    bool help = false;  // -h / --help

    bool has(const std::string& name) const { return options.count(name) != 0; }
    const std::string& get(const std::string& name) const { return options.at(name); }
};

// Parses `--name value` and `--name=value` for every name in
// `value_options`, plus -h/--help. Other arguments that start with '-' are
// rejected, except ones that look like numbers (e.g. "-1", ".5"), which are
// kept as positionals so they get a range error rather than "unknown option".
// Giving the same option twice is an error.
Args parse_args(const std::vector<std::string>& args, const std::set<std::string>& value_options);

// Strict numeric parsing: the whole string must be a number in range.
// Throws UsageError naming `what` otherwise.
long long parse_int(const std::string& text, const std::string& what, long long min,
                    long long max);
double parse_double(const std::string& text, const std::string& what);

// Returns the seed if given, otherwise a fresh random one.
std::uint32_t resolve_seed(const std::optional<std::uint32_t>& seed);

}  // namespace nqueens::cli
