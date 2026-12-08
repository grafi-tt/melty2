#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# practrand.sh "structure" M seed swap [options...] : PractRand (RNG_test stdin32) on the output stream of the first M
# ops of the structure, i.e. build/gen "structure" M seed swap | RNG_test stdin32 options...
# The options are those of RNG_test, by default "-tlmin 512MB -tlmax 64GB -tlfail" (the reports at 512MB, 1GB, ...,
# 64GB, stopping at a failure; without -tlmin, RNG_test starts the reports after 1.5 seconds, at a length depending on
# the speed). gen is ../build/gen (MELTY2_VERIFY), or $GEN, and RNG_test is ../build/RNG_test
# (cmake -DMELTY2_VERIFY_PRACTRAND=ON), or $RNG_TEST. The key is that of melty2_init(seed, 0, 0, 0), modified by
# MELTY2_KEYMOD (see keymod.hpp); swap = 1 swaps the halves of the counter.
set -e
here=$(cd "$(dirname "$0")" && pwd)
if [ $# -lt 4 ]; then
    echo 'usage: practrand.sh "structure" M seed swap [RNG_test options...]' >&2
    exit 1
fi
st=$1; M=$2; seed=$3; swap=$4; shift 4
[ $# -eq 0 ] && set -- -tlmin 512MB -tlmax 64GB -tlfail
gen=${GEN:-$here/../build/gen}
rng_test=${RNG_TEST:-$here/../build/RNG_test}
if [ ! -x "$gen" ]; then
    echo "practrand.sh: no $gen (cmake -DMELTY2_VERIFY=ON, or set GEN)" >&2
    exit 1
fi
if [ ! -x "$rng_test" ]; then
    echo "practrand.sh: no $rng_test (cmake -DMELTY2_VERIFY_PRACTRAND=ON, or set RNG_TEST)" >&2
    exit 1
fi
# (compile the structure first, so that an error is not hidden in the pipe)
"$gen" "$st" "$M" "$seed" "$swap" | head -c 4 > /dev/null
"$gen" "$st" "$M" "$seed" "$swap" | "$rng_test" stdin32 "$@"
