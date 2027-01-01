#!/bin/sh
# Build BloodBar.app so macOS can show Bluetooth, Screen Recording and Apple Events prompts.
set -eu
cd "$(dirname "$0")/.."
export PATH="${HOME}/.blood/bin:${PATH}"
blood build --release -o /tmp/bloodbar-unix
app="${1:-../dist/BloodBar.app}"
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp macos/Info.plist "$app/Contents/Info.plist"
cp macos/BloodBar.icns "$app/Contents/Resources/BloodBar.icns"
cp native/blood.metal "$app/Contents/Resources/blood.metal"
cp /tmp/bloodbar-unix "$app/Contents/MacOS/bloodbar"
codesign --force --sign - "$app" >/dev/null
echo "$app"
