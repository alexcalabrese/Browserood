#!/bin/sh
# Makes a draft release on GitHub from the programs that CI built: tools/release.sh
# Nobody sees it until you publish it there. Needs `gh`, and a passing CI run of what's on main now.
set -eu
cd "$(dirname "$0")/.."
version=$(sed -n 's/^ *version: "\(.*\)"$/\1/p' package.blood)
tag="v$version"
if grep -q '^#define UPDATE_KEY ""' native/update_key.h; then
    echo "There's no key to sign updates with yet. Run tools/update-key.sh once, and commit native/update_key.h." >&2
    exit 1
fi
gh api "repos/{owner}/{repo}/releases" --paginate --jq '.[].tag_name' | grep -qx "$tag" && {
    echo "$tag exists already. Raise the version in package.blood and src/prefs.blood, or delete the draft." >&2
    exit 1
}

# A squashed merge is a new commit with the same files, so compare the files: no second run needed.
commit=$(gh api "repos/{owner}/{repo}/commits/main" --jq .sha)
files=$(gh api "repos/{owner}/{repo}/commits/main" --jq .commit.tree.sha)
run=
for pair in $(gh run list --workflow ci.yml --event workflow_dispatch --status success --limit 20 --json databaseId,headSha --jq '.[] | "\(.databaseId):\(.headSha)"'); do
    if [ "$(gh api "repos/{owner}/{repo}/commits/${pair#*:}" --jq .commit.tree.sha)" = "$files" ]; then
        run=${pair%%:*}
        break
    fi
done
[ -n "$run" ] || {
    echo "CI hasn't passed for what's on main. Run: gh workflow run ci.yml --ref main" >&2
    exit 1
}

out=dist/release
rm -rf "$out"
mkdir -p "$out"
gh run download "$run" --dir "$out/ci" --name browserood-macos --name browserood-windows --name browserood-linux
mv "$out/ci/browserood-macos/Browserood-macOS.dmg" "$out/"
mv "$out/ci/browserood-windows/Browserood-Windows.zip" "$out/"
mv "$out/ci/browserood-linux/browserood-linux.tar.gz" "$out/Browserood-Linux.tar.gz"
rm -r "$out/ci"
tools/feeds.sh "$out" "$version"
(cd "$out" && shasum -a 256 Browserood-* > SHA256SUMS.txt)
gh release create "$tag" --draft --target "$commit" --title "Browserood $version" --notes-file tools/release-notes.md "$out"/*
