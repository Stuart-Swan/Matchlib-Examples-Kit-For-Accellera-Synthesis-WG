#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${SYSTEMC_HOME:?Run source setenvs.sh from the kit root first}"
inc=../../include
if [ ! -f "$inc/systemc-hls" ]; then inc="$SYSTEMC_HOME/../mini_matchlib/include"; fi
inc="${MINI_MATCHLIB_INCLUDE:-$inc}"
g++ -std=c++11 -g -DSC_INCLUDE_DYNAMIC_PROCESSES "$@" \
    -I"$inc" -I"$SYSTEMC_HOME/include" -I"$SYSTEMC_HOME/src" \
    testbench.cpp -L"$SYSTEMC_HOME/lib-linux64" -o sim_sc -lsystemc -lpthread
