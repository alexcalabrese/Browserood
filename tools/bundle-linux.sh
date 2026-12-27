#!/bin/sh
# Builds dist/browserood-linux.tar.gz: the program, and beside it the one library that distributions
# don't have.
set -eu
cd "$(dirname "$0")/.."
out=dist/browserood-linux
mkdir -p "$out/lib"
"${BLOOD:-blood}" build browserood.main -o "$out/browserood"
cp /usr/local/lib/libwgpu_native.so "$out/lib/"
cp tools/wgpu-native-LICENSE "$out/lib/"
cp LICENSE tools/blood-NOTICES.txt "$out/"
# The app replaces itself only where this file is, and tells by it which version it got.
sed -n 's/^ *version: "\(.*\)"$/\1/p' package.blood > "$out/version.txt"
patchelf --set-rpath '$ORIGIN/lib' "$out/browserood"
tar -C dist -czf dist/browserood-linux.tar.gz browserood-linux
echo dist/browserood-linux.tar.gz
