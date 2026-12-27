#!/bin/sh
# Installs what building Browserood on Ubuntu 24.04 needs: a compiler, the libraries behind Blood's ui
# package, and the pinned wgpu-native, which Ubuntu doesn't have.
set -eu
version=v29.0.1.1
sum=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
sudo apt-get update -qq
sudo apt-get install -y -qq clang-19 lld-19 patchelf unzip libwayland-dev libxkbcommon-dev \
    libxcb1-dev libxcb-randr0-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev
tmp=$(mktemp -d)
curl -fsSL --retry 5 "https://github.com/gfx-rs/wgpu-native/releases/download/$version/wgpu-linux-x86_64-release.zip" -o "$tmp/wgpu.zip"
echo "$sum  $tmp/wgpu.zip" | sha256sum -c -
unzip -q "$tmp/wgpu.zip" -d "$tmp/wgpu"
sudo mkdir -p /usr/local/include/webgpu /usr/local/lib
sudo cp "$tmp"/wgpu/include/webgpu/*.h /usr/local/include/webgpu/
sudo cp "$tmp"/wgpu/lib/libwgpu_native.so /usr/local/lib/
sudo ldconfig
rm -rf "$tmp"
