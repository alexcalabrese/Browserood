#!/bin/sh
# Makes the key that signs updates, once: tools/update-key.sh
# The secret half stays in your Keychain. The public half goes in native/update_key.h, to commit.
# Back the secret up somewhere offline: without it, nobody who has the app can get another update.
#   tools/update-key.sh --backup <file>   writes the secret to a new file
set -eu
from=$PWD
cd "$(dirname "$0")/.."
keys=$(tools/sparkle.sh)/bin/generate_keys
if [ "${1:-}" = --backup ]; then
    # Never inside a repository, where it could be committed by accident.
    folder=$(cd "$from" && cd "$(dirname "$2")" && pwd -P)
    if git -C "$folder" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        echo "$folder is in a Git repository. Choose another place, such as a USB stick." >&2
        exit 1
    fi
    umask 077
    "$keys" --account browserood -x "$folder/$(basename "$2")"
    exit
fi
"$keys" --account browserood
public=$("$keys" --account browserood -p)
sed "s|^#define UPDATE_KEY .*|#define UPDATE_KEY \"$public\"|" native/update_key.h > native/update_key.h.new
mv native/update_key.h.new native/update_key.h
echo "Wrote native/update_key.h. Commit it, then make a backup: tools/update-key.sh --backup <file>"
