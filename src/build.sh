#!/bin/sh
# build.sh [folder] [name]: builds <folder>/mod.c + <name>.def into dist/<name>.dll
# Default: the population mod (mod.c + version.def)
# Needs clang, ld.lld and llvm-dlltool. If they are not on PATH, set LLVM to their folder:
#   LLVM=/path/to/llvm/bin sh build.sh
set -e; cd "$(dirname "$0")"
T=${LLVM:+$LLVM/}; D=${1:-.}; L=${2:-version}
"${T}llvm-dlltool" -m i386:x86-64 -d kernel32.def -l libkernel32.a
"${T}clang" --target=x86_64-pc-windows-gnu -O2 -ffreestanding -fno-stack-protector -fasynchronous-unwind-tables -mno-stack-arg-probe -Wall -Wno-unused-parameter -Wno-unused-function -c "$D/mod.c" -o "$D/mod.o"
mkdir -p ../dist
"${T}ld.lld" -m i386pep -shared -e DllMain "$D/mod.o" "$D/$L.def" libkernel32.a -o "../dist/$L.dll"
