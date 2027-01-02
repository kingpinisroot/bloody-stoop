#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
exec 9>/tmp/bloody-stoop-build.lock
flock 9
umask 022
export LC_ALL=C SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1798675200}"
unset LD_LIBRARY_PATH LD_PRELOAD
# shellcheck disable=SC1091
source /etc/os-release
[[ $ID == ubuntu && $VERSION_ID == 26.04 && $(dpkg --print-architecture) == amd64 ]] ||
    { echo "Requires Ubuntu 26.04 amd64" >&2; exit 1; }
blood --version | grep -F 'blood 0.0.26 (#9278c48e,'
toolchain=$(dirname "$(realpath "$(command -v blood)")")
version=0.2.0~blood+local.20270102.2
id=io.github.kingpinisroot.bloody_stoopd
vendor=packages/voice/vendor
grep -Fx 'mode: generic-baseline' "$vendor/PROVENANCE.txt"
(cd "$vendor/lib" && sha256sum -c ../SHA256SUMS)
sh packaging/deb/preinst install
desktop-file-validate "packaging/deb/files/$id.desktop"

mkdir -p target
work=$(mktemp -d target/deb.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
pkg=$work/debian/bloody-stoop
bin=$pkg/usr/bin
doc=$pkg/usr/share/doc/bloody-stoop
mkdir -p "$bin" "$doc" "$pkg/DEBIAN"
blood load .
blood check
for name in bloody_stoop bloody_stoop_app bloody_stoop_desktop; do
    blood build "$name.main" -o "$work/$name"
    install -m755 "$work/$name" "$bin/${name//_/-}"
done
readelf -d "$bin/bloody-stoop-app" | grep -F '[libwgpu_native.so]'
readelf -d "$bin/bloody-stoop-app" | grep -F 'Library runpath: [/usr/local/lib]'
install -m755 packaging/deb/preinst "$pkg/DEBIAN/"
# The file name is the daemon's portal app ID: GNOME's dialogs then name the app.
install -Dm644 "packaging/deb/files/$id.desktop" "$pkg/usr/share/applications/$id.desktop"
for size in 64 128; do
    install -Dm644 "site/assets/icon-$size.png" "$pkg/usr/share/icons/hicolor/${size}x$size/apps/$id.png"
done
test -s packaging/deb/README.md
install -m644 packaging/deb/README.md "$doc/"
install -m644 "$vendor/licenses/LICENSE" "$doc/transcribe-LICENSE"
install -m644 "$vendor/licenses/THIRD-PARTY-LICENSES.md" "$doc/"
for notice in LICENSE UNICODE-LICENSE.txt THIRD-PARTY-NOTICES.md; do
    install -m644 "$toolchain/$notice" "$doc/blood-$notice"
done
printf 'Source: bloody-stoop\n\nPackage: bloody-stoop\nArchitecture: amd64\n' > "$work/debian/control"
deps=$(cd "$work" && dpkg-shlibdeps -O debian/bloody-stoop/usr/bin/*)
[[ $deps == shlibs:Depends=libc6* ]]
cat > "$pkg/DEBIAN/control" <<CONTROL
Package: bloody-stoop
Version: $version
Architecture: amd64
Section: utils
Priority: optional
Maintainer: bloody-stoop local builds <build@localhost.invalid>
Installed-Size: $(du -sk "$pkg/usr" | cut -f1)
Depends: ${deps#shlibs:Depends=}, ca-certificates
Recommends: xdg-desktop-portal-gnome, pipewire, xwayland
Suggests: pipewire-bin, speech-dispatcher
Description: Desktop agent for GNOME, local test build for Ubuntu 26.04
 Includes the control center, the NDJSON core and the desktop daemon.
 Requires the exact local wgpu-native v29.0.1.1 build in /usr/local/lib.
CONTROL
(cd "$pkg" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums)
deb=bloody-stoop_${version}_amd64.deb
dpkg-deb --root-owner-group -Zxz --threads-max=1 --build "$pkg" "$work/$deb"
dpkg-deb -I "$work/$deb"
dpkg-deb -c "$work/$deb"
dpkg-deb -R "$work/$deb" "$work/check"
(cd "$work/check" && md5sum -c DEBIAN/md5sums)
env -i PATH=/usr/bin:/bin python3 -I packaging/deb/smoke.py "$work/check"
mv -T "$work/$deb" "target/$deb"
sha256sum "target/$deb"
