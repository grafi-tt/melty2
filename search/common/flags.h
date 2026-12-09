// SPDX-License-Identifier: Apache-2.0
//
// The command lines of the search tools: abseil's flags (ABSL_FLAG in the tool, "--name=value" or "--name value",
// a bool flag also "--name" and "--noname"; --help lists them), and the positional arguments.
//
// parse_flags() parses the flags of argv (an unknown or malformed flag is an error: abseil prints it and exits),
// and returns the positional arguments (views of argv), without the program name; flags and arguments may come in any
// order, and
// "--" ends the flags. usage() prints the usage message and exits with 1, for wrong arguments.
#pragma once

#include <string_view>
#include <vector>

// (for ABSL_FLAG and absl::GetFlag in the tools)
#include "absl/flags/flag.h"

namespace melty2::search {

// the positional arguments of the command line, after its flags are parsed; usage is "tool [flags] args...: what"
std::vector<std::string_view> parse_flags(int argc, char** argv, std::string_view usage);

// the usage message to stderr, and exit with 1
[[noreturn]] void usage();

}  // namespace melty2::search
