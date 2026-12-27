#!/bin/sh
# Writes the files that tell the app about a new version, one per system, and signs the downloads with
# the key from tools/update-key.sh: tools/feeds.sh <folder with the three downloads> <version>
set -eu
cd "$(dirname "$0")/.."
out=$1 version=$2
page=https://github.com/alexcalabrese/Browserood/releases
from=${BROWSEROOD_DOWNLOADS:-$page/download/v$version/}
sparkle=$(tools/sparkle.sh)/bin
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# The secret comes from the Keychain, or from a file when testing.
if [ -n "${BROWSEROOD_SECRET_KEY:-}" ]; then
    set -- --ed-key-file "$BROWSEROOD_SECRET_KEY"
else
    set -- --account browserood
fi

# macOS: Sparkle's own tool, which signs the feed too.
mkdir "$work/mac"
cp "$out/Browserood-macOS.dmg" "$work/mac/"
"$sparkle/generate_appcast" "$@" --maximum-deltas 0 --download-url-prefix "$from" --link "$page/tag/v$version" "$work/mac"
grep -q "<sparkle:version>$version</sparkle:version>" "$work/mac/appcast.xml" && grep -q 'sparkle:edSignature=' "$work/mac/appcast.xml" || {
    echo "The Mac feed doesn't offer a signed $version. Was the app built with the key in native/update_key.h?" >&2
    exit 1
}

# Windows: the same format, but WinSparkle takes no signed feeds. native/win_updates.c makes up for it.
zip=$out/Browserood-Windows.zip
cat > "$work/windows.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<rss version="2.0" xmlns:sparkle="http://www.andymatuschak.org/xml-namespaces/sparkle">
    <channel>
        <title>Browserood</title>
        <item>
            <title>$version</title>
            <link>$page/tag/v$version</link>
            <sparkle:version>$version</sparkle:version>
            <enclosure url="${from}Browserood-Windows.zip" sparkle:os="windows-x64" length="$(($(wc -c < "$zip")))" type="application/octet-stream" sparkle:edSignature="$("$sparkle/sign_update" "$@" -p "$zip")"/>
        </item>
    </channel>
</rss>
XML

# Linux: a signature of what follows it. native/linux_updates.c reads this.
sum=$(shasum -a 256 "$out/Browserood-Linux.tar.gz" | cut -d ' ' -f 1)
echo "browserood linux-x64 $version $sum" > "$work/linux"
{ "$sparkle/sign_update" "$@" -p "$work/linux"; cat "$work/linux"; } > "$work/linux.txt"

# All or none.
cp "$work/mac/appcast.xml" "$out/appcast.xml"
cp "$work/windows.xml" "$out/appcast-windows.xml"
cp "$work/linux.txt" "$out/update-linux.txt"
echo "$out/appcast.xml $out/appcast-windows.xml $out/update-linux.txt"
