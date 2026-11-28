#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
version="${1:-0.3.0~desktop1}"
arch="$(dpkg --print-architecture)"
case "$arch" in amd64|arm64) ;; *) exit 1;; esac
# Reuse the complete Base build, tests, engine and vendored score assets.
RPIT3K_EMBEDDED_OVERRIDE=OFF bash packaging/build-deb.sh "$version" "" general
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
dpkg-deb -x "dist/rpi-ton3k_${version}_${arch}.deb" "$work/base"
root="$work/desktop"
prefix="$root/usr/lib/ton3k-desktop"
mkdir -p "$prefix" "$root/DEBIAN" "$root/usr/bin" "$root/usr/share/applications" "$root/usr/share/doc"
cp -a "$work/base/usr/lib/rpi-ton3k/rpi" "$work/base/usr/lib/rpi-ton3k/build-rpi" "$prefix/"
install -Dm644 desktop/ton3k.py "$prefix/desktop/ton3k.py"
install -Dm644 rpi/desktop_ipc.py "$prefix/rpi/desktop_ipc.py"
cp -a "$work/base/usr/share/doc/rpi-ton3k" "$root/usr/share/doc/ton3k-desktop"
python3 - "$prefix/rpi/build-info.json" <<'PY'
import json,sys
from pathlib import Path
p=Path(sys.argv[1]); data=json.loads(p.read_text()); data["edition"]="Desktop Linux";p.write_text(json.dumps(data))
PY
cat > "$root/usr/bin/ton3k-desktop" <<'SH'
#!/bin/sh
exec /usr/bin/python3 /usr/lib/ton3k-desktop/desktop/ton3k.py "$@"
SH
chmod 755 "$root/usr/bin/ton3k-desktop"
cat > "$root/usr/share/applications/ton3k-desktop.desktop" <<'DESKTOP'
[Desktop Entry]
Name=TON3K
Comment=Neural guitar processing platform
Exec=ton3k-desktop
Icon=audio-card
Terminal=false
Type=Application
Categories=AudioVideo;Audio;
DESKTOP
cat > "$root/DEBIAN/control" <<EOF
Package: ton3k-desktop
Version: $version
Architecture: $arch
Maintainer: TON3K contributors
Depends: python3, python3-pyqt6, python3-pyqt6.qtwebengine, libasound2t64, libstdc++6, libc6, alsa-utils, ffmpeg, ca-certificates, util-linux
Section: sound
Priority: optional
Description: TON3K Base in a desktop window
 Reuses the Base controller, web UI and native audio engine without a system service.
EOF
# Verify the staged UI and controller are byte-identical to Base.
cmp rpi/web.html "$prefix/rpi/web.html"
cmp rpi/server.py "$prefix/rpi/server.py"
"$prefix/build-rpi/rpit3k" --bypass --verify
python3 "$prefix/desktop/ton3k.py" --help
python3 desktop/test_desktop.py "$prefix"
dpkg-deb --root-owner-group --build "$root" "dist/ton3k-desktop_${version}_${arch}.deb"
