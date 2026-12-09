// SPDX-License-Identifier: Apache-2.0
//
// The command lines of the search tools (see common/flags.hpp).
#include "common/flags.hpp"

#include <cstdlib>
#include <format>
#include <iostream>

#include "absl/flags/parse.h"
#include "absl/flags/usage.h"
#include "absl/flags/usage_config.h"

namespace melty2::search {

std::vector<std::string_view> parse_flags(int argc, char** argv, std::string_view usage) {
    absl::SetProgramUsageMessage(usage);
    // --help lists the flags of the tools (by default only those of a file named as the program, e.g. sa_cpu.cc),
    // not those of abseil (--helpfull)
    absl::FlagsUsageConfig config;
    config.contains_help_flags =
        config.contains_helpshort_flags = [](std::string_view file) { return file.find("absl/") == file.npos; };
    absl::SetFlagsUsageConfig(config);
    const std::vector<char*> args = absl::ParseCommandLine(argc, argv);
    return {args.begin() + 1, args.end()};
}

void usage() {
    std::cerr << std::format("usage: {}\n(--help for the flags)\n", absl::ProgramUsageMessage());
    std::exit(1);
}

}  // namespace melty2::search
