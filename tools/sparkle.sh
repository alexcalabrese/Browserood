#!/bin/sh
# Downloads Sparkle once, checks it, and prints the folder it's in. Sparkle updates the Mac app.
# To move to a newer one, change the version and the checksum together.
set -eu
cd "$(dirname "$0")/.."
version=2.11.1
sum=d1ab0b72bb04127d1bc3c530a65521a69399149c772d18937e4b5a18a73ade98
out=$PWD/dist/sparkle-$version
if [ ! -d "$out" ]; then
    mkdir -p dist
    part=$(mktemp -d dist/sparkle.XXXXXX)
    trap 'rm -rf "$part"' EXIT
    curl -fsSL --retry 5 -o "$part/sparkle.tar.xz" "https://github.com/sparkle-project/Sparkle/releases/download/$version/Sparkle-$version.tar.xz"
    echo "$sum  $part/sparkle.tar.xz" | shasum -a 256 -c - >&2
    mkdir "$part/out"
    tar -xf "$part/sparkle.tar.xz" -C "$part/out"
    mv "$part/out" "$out"
fi
echo "$out"
