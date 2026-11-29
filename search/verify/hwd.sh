#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# hwd.sh "structure" M seed swap [options...] : the Hamming-weight dependency test (hwd32) on the output stream of the
# first M ops of the structure, i.e. run.sh gen "structure" M seed swap | hwd32 options...
# The options are those of hwd32, by default "1e14 --progress --low-pv=1e-20" (up to 10^14 bytes, the p-values as they
# go, stopping below 1e-20). hwd32 is ../build/hwd32 (cmake -DMELTY2_VERIFY_HWD=ON), or $HWD32. The key is that of
# melty2_init(seed, 0, 0, 0), modified by MELTY2_KEYMOD (see keymod.hpp); swap = 1 swaps the halves of the counter.
set -e
here=$(cd "$(dirname "$0")" && pwd)
if [ $# -lt 4 ]; then
    echo 'usage: hwd.sh "structure" M seed swap [hwd32 options...]' >&2
    exit 1
fi
st=$1; M=$2; seed=$3; swap=$4; shift 4
[ $# -eq 0 ] && set -- 1e14 --progress --low-pv=1e-20
hwd32=${HWD32:-$here/../build/hwd32}
if [ ! -x "$hwd32" ]; then
    echo "hwd.sh: no $hwd32 (cmake -DMELTY2_VERIFY_HWD=ON, or set HWD32)" >&2
    exit 1
fi
# (build the generator first, so that a build error is not hidden in the pipe)
"$here/run.sh" gen "$st" "$M" "$seed" "$swap" | head -c 4 > /dev/null
"$here/run.sh" gen "$st" "$M" "$seed" "$swap" | "$hwd32" "$@"
