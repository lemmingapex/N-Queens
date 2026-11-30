#include "cli.hpp"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <random>

namespace nqueens::cli {

namespace {

bool looks_like_number(const std::string& arg) {
    return arg.size() > 1 &&
           (std::isdigit(static_cast<unsigned char>(arg[1])) || arg[1] == '.');
}

}  // namespace

Args parse_args(const std::vector<std::string>& argv, const std::set<std::string>& value_options) {
    Args args;
    for (size_t i = 0; i < argv.size(); ++i) {
        const std::string& arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            args.help = true;
            continue;
        }
        if (arg.empty() || arg[0] != '-' || looks_like_number(arg)) {
            args.positional.push_back(arg);
            continue;
        }
        if (arg.rfind("--", 0) != 0) {
            throw UsageError("unknown option '" + arg + "'");
        }

        const size_t equals = arg.find('=');
        const std::string name = arg.substr(2, equals == std::string::npos ? std::string::npos : equals - 2);
        if (value_options.count(name) == 0) {
            throw UsageError("unknown option '--" + name + "'");
        }
        std::string value;
        if (equals != std::string::npos) {
            value = arg.substr(equals + 1);
        } else if (i + 1 < argv.size()) {
            value = argv[++i];
        } else {
            throw UsageError("--" + name + " requires a value");
        }
        if (!args.options.emplace(name, value).second) {
            throw UsageError("--" + name + " given more than once");
        }
    }
    return args;
}

long long parse_int(const std::string& text, const std::string& what, long long min,
                    long long max) {
    errno = 0;
    char* end = nullptr;
    const long long value = std::strtoll(text.c_str(), &end, 10);
    if (text.empty() || *end != '\0' || errno == ERANGE) {
        throw UsageError(what + " must be an integer, got '" + text + "'");
    }
    if (value < min || value > max) {
        throw UsageError(what + " must be between " + std::to_string(min) + " and " +
                         std::to_string(max) + ", got " + text);
    }
    return value;
}

double parse_double(const std::string& text, const std::string& what) {
    errno = 0;
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (text.empty() || *end != '\0' || errno == ERANGE || !std::isfinite(value)) {
        throw UsageError(what + " must be a number, got '" + text + "'");
    }
    return value;
}

std::uint32_t resolve_seed(const std::optional<std::uint32_t>& seed) {
    if (seed) {
        return *seed;
    }
    std::random_device device;
    return device();
}

}  // namespace nqueens::cli
