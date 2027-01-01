#!/bin/sh
# Build BloodBar.app so macOS can show Bluetooth, Screen Recording and Apple Events prompts.
set -eu
cd "$(dirname "$0")/.."
export PATH="${HOME}/.blood/bin:${PATH}"
blood build --release -o /tmp/bloodbar-unix
app="${1:-../dist/BloodBar.app}"
rm -rf "$app"
mkdir -p "$app/Contents/MacOS/native/fonts" "$app/Contents/Resources"
cp macos/Info.plist "$app/Contents/Info.plist"
cp native/blood.metal "$app/Contents/Resources/blood.metal"
cp native/fonts/FluentSystemIcons-Regular.ttf "$app/Contents/MacOS/native/fonts/"
cp native/fonts/FluentSystemIcons-Regular.ttf "$app/Contents/Resources/"
cp /tmp/bloodbar-unix "$app/Contents/MacOS/bloodbar"
codesign --force --sign - "$app" >/dev/null
echo "$app"
