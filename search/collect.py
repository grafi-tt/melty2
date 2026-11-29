# SPDX-License-Identifier: Apache-2.0
"""Collect the candidate structures from the logs of sa, for rank.

sa logs the best structure so far every 100 iterations to stderr ("it=N cur=F best=F structure"),
and the final best structure on the second line of stdout. This script reads the given files (the
stderr and stdout of sa), and prints every distinct structure once as "name<TAB>structure",
where the name is the file name without the extension and the iteration where the structure first
appeared ("final" for stdout), e.g. "L20_gr_s601@1200".
"""
import argparse
import os

import arx

parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument("files", nargs="+", help="stderr (.err) and stdout (.out) files of sa")
args = parser.parse_args()

seen = set()
for path in args.files:
    job = os.path.splitext(os.path.basename(path))[0]
    with open(path) as f:
        lines = f.read().splitlines()
    found = []
    if lines and lines[0].startswith("valid="):
        if len(lines) > 1:
            found.append(("final", lines[1].strip()))
    else:
        for line in lines:
            # (the progress lines of sa: "it=N cur=F best=F structure", after the prefix of abseil's LOG,
            # "I1127 15:03:05.568861   94958 sa.cc:425] ", in the logs since sa logs by abseil)
            line = line.split("] ", 1)[1] if line[:1] in "IWEF" and "] it=" in line else line
            if line.startswith("it="):
                fields = line.split(" ", 3)
                if len(fields) == 4:
                    found.append((fields[0][3:], fields[3].strip()))
    for where, structure in found:
        structure = arx.to_string(arx.parse(structure))  # the same form for the same structure
        if structure and structure not in seen:
            seen.add(structure)
            print(f"{job}@{where}\t{structure}")
