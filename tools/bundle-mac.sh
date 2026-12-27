#!/bin/sh
# Builds dist/Browserood.app, with Sparkle inside to update it once native/update_key.h has a key.
# macOS sends links only to an app bundle, not to a bare binary.
# The signature is ad hoc: fine on this Mac, but on others macOS asks people to allow the app once.
set -eu
cd "$(dirname "$0")/.."
version=$(sed -n 's/^ *version: "\(.*\)"$/\1/p' package.blood)
app=dist/Browserood.app
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp icons/browserood.icns LICENSE tools/blood-NOTICES.txt "$app/Contents/Resources/"
"${BLOOD:-blood}" build -o "$app/Contents/MacOS/browserood"

# Without the public key updates couldn't be checked, so then the app doesn't look for any. The feed
# has to be signed as well, so nobody else can offer a version, not even an old one.
updates=
feed=${BROWSEROOD_FEED:-https://github.com/alexcalabrese/Browserood/releases/latest/download/appcast.xml}
key=${BROWSEROOD_UPDATE_KEY:-$(sed -n 's/^#define UPDATE_KEY "\(.*\)"$/\1/p' native/update_key.h)}
if [ -n "$key" ]; then
    sparkle=$(tools/sparkle.sh)
    framework=$app/Contents/Frameworks/Sparkle.framework
    mkdir -p "$app/Contents/Frameworks"
    cp -R "$sparkle/Sparkle.framework" "$framework"
    cp "$sparkle/LICENSE" "$app/Contents/Resources/Sparkle-LICENSE.txt"
    # Leave out what this app doesn't use: the sandbox's helpers, headers, other languages and Intel.
    rm -rf "$framework/XPCServices" "$framework/Headers" "$framework/PrivateHeaders" "$framework/Modules"
    inside=$framework/Versions/B
    rm -rf "$inside/XPCServices" "$inside/Headers" "$inside/PrivateHeaders" "$inside/Modules"
    find "$inside" -name '*.lproj' ! -name en.lproj ! -name Base.lproj -prune -exec rm -rf {} +
    for program in "$inside/Sparkle" "$inside/Autoupdate" "$inside/Updater.app/Contents/MacOS/Updater"; do
        lipo "$program" -thin arm64 -output "$program.thin"
        chmod +x "$program.thin"
        mv "$program.thin" "$program"
    done
    codesign --force --sign - "$inside/Autoupdate"
    codesign --force --sign - "$inside/Updater.app"
    codesign --force --sign - "$framework"
    updates="<key>SUFeedURL</key><string>$feed</string>
    <key>SUPublicEDKey</key><string>$key</string>
    <key>SUEnableAutomaticChecks</key><true/>
    <key>SURequireSignedFeed</key><true/>
    <key>SUVerifyUpdateBeforeExtraction</key><true/>"
fi

cat > "$app/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleIdentifier</key><string>app.browserood</string>
    <key>CFBundleName</key><string>Browserood</string>
    <key>CFBundleExecutable</key><string>browserood</string>
    <key>CFBundleIconFile</key><string>browserood</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>$version</string>
    <key>CFBundleVersion</key><string>$version</string>
    <key>LSMinimumSystemVersion</key><string>15.0</string>
    <key>LSUIElement</key><true/>
    <key>NSHighResolutionCapable</key><true/>
    $updates
    <key>CFBundleURLTypes</key>
    <array>
        <dict>
            <key>CFBundleURLName</key><string>Web link</string>
            <key>CFBundleTypeRole</key><string>Viewer</string>
            <key>CFBundleURLSchemes</key><array><string>http</string><string>https</string></array>
        </dict>
    </array>
</dict>
</plist>
EOF
plutil -lint -s "$app/Contents/Info.plist"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
echo "$app"
