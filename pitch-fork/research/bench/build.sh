#!/bin/bash
# Aufruf: EXT=<Ordner mit signalsmith-stretch, signalsmith-linear, rubberband> ./build.sh
set -e; cd "$(dirname "$0")"; mkdir -p build/inc
ln -sfn "$EXT/signalsmith-linear" build/inc/signalsmith-linear
[ -f build/rb.o ] || g++ -O3 -std=c++17 -c "$EXT/rubberband/single/RubberBandSingle.cpp" -o build/rb.o
g++ -O3 -ffast-math -std=c++20 bench.cpp build/rb.o -Ibuild/inc -I"$EXT/signalsmith-linear/include" -I"$EXT/signalsmith-stretch" -I"$EXT/rubberband" -lpthread -o build/bench
