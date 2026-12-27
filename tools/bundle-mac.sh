#!/bin/sh
# Builds dist/Browserood.app. macOS sends links only to an app bundle, not to a bare binary.
# The signature is ad hoc: fine on this Mac, but on others macOS asks people to allow the app once.
set -eu
cd "$(dirname "$0")/.."
version=$(sed -n 's/^ *version: "\(.*\)"$/\1/p' package.blood)
app=dist/Browserood.app
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp icons/browserood.icns LICENSE tools/blood-NOTICES.txt "$app/Contents/Resources/"
"${BLOOD:-blood}" build -o "$app/Contents/MacOS/browserood"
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
echo "$app"
