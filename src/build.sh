#!/bin/sh
# DKProbe + DKUI build — clang + lld cross-compile to arm64-apple-ios15.0 (iSH / Alpine aarch64)
set -e
CC=${CC:-clang}
TARGET=arm64-apple-ios15.0

echo "[1/4] compile C"
$CC -target $TARGET -c -O1 -fno-builtin -fno-stack-protector -o DKProbe.o DKProbe.c

echo "[2/4] compile ObjC UI"
$CC -x objective-c -target $TARGET -c -fobjc-runtime=ios-15.0 -fblocks -O1 \
    -fno-stack-protector -I. -o DKUI.o DKUI.m

echo "[3/4] link dylib"
$CC -target $TARGET -dynamiclib -nostdlib -undefined dynamic_lookup \
    -fuse-ld=lld -fno-stack-protector -O1 -Wl,-adhoc_codesign \
    -o DKProbe.dylib DKProbe.o DKUI.o

echo "[4/4] strip"
llvm-strip -s DKProbe.dylib || echo "warn: strip failed"

echo "OK DKProbe.dylib $(ls -l DKProbe.dylib | awk '{print $5}') bytes"
