#!/bin/sh
# Build the Linux release files: BloodBar-linux-x86_64.AppImage and BloodBar-linux-amd64.deb
set -eu
root="$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)"
unix="$root/unix"
out="${1:-$root/dist}"
ver="${BLOODBAR_VERSION:-}"
if [ -z "$ver" ]; then
  ver="$(sed -n 's/^[[:space:]]*version:[[:space:]]*"\([^"]*\)".*/\1/p' "$unix/package.blood" | head -1)"
fi
ver="${ver#v}"
mkdir -p "$out"
export PATH="${HOME}/.blood/bin:${PATH}"

cd "$unix"
blood build --release -o "$out/bloodbar"

stage="$out/linux-stage"
rm -rf "$stage"
mkdir -p "$stage/usr/bin/native/fonts" "$stage/usr/share/applications" \
  "$stage/usr/share/icons/hicolor/256x256/apps" "$stage/usr/share/bloodbar"
cp "$out/bloodbar" "$stage/usr/bin/bloodbar"
chmod 755 "$stage/usr/bin/bloodbar"
cp "$unix/native/blood.vert" "$unix/native/blood.frag" "$stage/usr/bin/"
cp "$unix/native/fonts/FluentSystemIcons-Regular.ttf" "$stage/usr/bin/native/fonts/"
cp "$unix/native/fonts/LICENSE-FluentSystemIcons.txt" "$stage/usr/share/bloodbar/"
cp "$root/LICENSE" "$stage/usr/share/bloodbar/LICENSE"
cp "$unix/linux/bloodbar.desktop" "$stage/usr/share/applications/bloodbar.desktop"
# The Windows icon holds PNG frames. The 256 px frame is the Linux icon.
python3 - "$root/assets/bar.ico" "$stage/usr/share/icons/hicolor/256x256/apps/bloodbar.png" <<'PY'
import struct, sys
from pathlib import Path
src, dest = Path(sys.argv[1]), Path(sys.argv[2])
data = src.read_bytes()
count = struct.unpack_from('<H', data, 4)[0]
best = None
off = 6
for _ in range(count):
    w = data[off] or 256
    size, start = struct.unpack_from('<II', data, off + 8)
    if best is None or w > best[0]:
        best = (w, start, size)
    off += 16
dest.write_bytes(data[best[1]:best[1] + best[2]])
PY

# Debian package
debroot="$out/deb"
rm -rf "$debroot"
mkdir -p "$debroot/DEBIAN"
cp -a "$stage/usr" "$debroot/"
cat > "$debroot/DEBIAN/control" <<EOF
Package: bloodbar
Version: $ver
Section: utils
Priority: optional
Architecture: amd64
Depends: libx11-6, libxcomposite1, libxfixes3, libdbus-1-3, libgdk-pixbuf-2.0-0, libwayland-client0, libegl1, libgl1, libfreetype6, libfontconfig1
Maintainer: Blood Bar <blood-bar@users.noreply.github.com>
Description: A taskbar made of liquid blood
 Blood Bar is a dock-style bar for Linux with the same liquid as the Windows bar.
EOF
dpkg-deb --build --root-owner-group "$debroot" "$out/BloodBar-linux-amd64.deb"

# AppImage
appdir="$out/BloodBar.AppDir"
rm -rf "$appdir"
mkdir -p "$appdir"
cp -a "$stage/usr" "$appdir/"
cp "$unix/linux/bloodbar.desktop" "$appdir/bloodbar.desktop"
cp "$stage/usr/share/icons/hicolor/256x256/apps/bloodbar.png" "$appdir/bloodbar.png"
cat > "$appdir/AppRun" <<'EOF'
#!/bin/sh
HERE="$(dirname "$(readlink -f "$0")")"
exec "$HERE/usr/bin/bloodbar" "$@"
EOF
chmod 755 "$appdir/AppRun"
tool="$out/appimagetool-x86_64.AppImage"
if [ ! -x "$tool" ]; then
  curl -fsSL -o "$tool" https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
  chmod +x "$tool"
fi
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$tool" "$appdir" "$out/BloodBar-linux-x86_64.AppImage"
chmod +x "$out/BloodBar-linux-x86_64.AppImage"
echo "$out/BloodBar-linux-x86_64.AppImage"
echo "$out/BloodBar-linux-amd64.deb"
