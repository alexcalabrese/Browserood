#!/bin/sh
# Builds dist/Browserood-macOS.dmg: the app, beside a link to Applications to drag it onto.
# It isn't signed by an Apple developer account, so macOS asks people to allow it once (README.md).
set -eu
cd "$(dirname "$0")/.."
tools/bundle-mac.sh
folder=$(mktemp -d)
trap 'rm -rf "$folder"' EXIT
cp -R dist/Browserood.app "$folder/"
ln -s /Applications "$folder/Applications"
hdiutil create -quiet -ov -volname Browserood -fs HFS+ -format UDZO -srcfolder "$folder" dist/Browserood-macOS.dmg
hdiutil verify -quiet dist/Browserood-macOS.dmg
echo dist/Browserood-macOS.dmg
