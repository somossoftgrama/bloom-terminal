#!/bin/bash
set -e

echo "=== Building DOOM in Blood (Native Terminal) ==="

# 1. Compile doom.blood to a native static library
echo "[1/2] Compiling doom.blood -> libdoom.a with Blood compiler..."
export PATH="$HOME/.blood/bin:$PATH"
blood build doom.tick --emit staticlib -o libdoom.a

# 2. Compile ANSI Truecolor terminal runner
echo "[2/2] Compiling doom_term with Clang..."
clang -O3 doom_term.c libdoom.a -o doom_term -lpthread -lm

echo "Build complete: ./doom_term"
echo "Run with: ./doom_term [path_to_doom1.wad]"
