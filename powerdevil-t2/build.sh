#!/usr/bin/bash
set -euo pipefail
src=$PWD
git clone --depth 1 --branch 6.8.4-1 https://gitlab.archlinux.org/archlinux/packaging/packages/powerdevil.git /tmp/powerdevil-arch
cd /tmp/powerdevil-arch
echo '5095679d76531d2b02d76ae71ca4f01c5d3fd52fbf49c8de6932c1042646ffc7  PKGBUILD' | sha256sum -c -
for key in keys/pgp/*.asc; do
    [[ ! -f "$key" ]] || gpg --import "$key"
done
while read -r fingerprint; do
    if ! gpg --list-keys "$fingerprint" >/dev/null 2>&1; then
        gpg --keyserver hkps://keyserver.ubuntu.com --recv-keys "$fingerprint"
    fi
done < <(makepkg --printsrcinfo | awk '$1=="validpgpkeys"{print $3}')
printf '\npkgrel=1.1\noptions+=(!lto !debug)\n' >> PKGBUILD
makepkg -so --noconfirm
popup=$(find "$PWD/src" -path '*/applets/batterymonitor/PopupDialog.qml' -print -quit)
test -s "$popup"
patch -p1 --fuzz=0 -d "${popup%/applets/batterymonitor/PopupDialog.qml}" < "$src/selector.patch"
export MAKEFLAGS="-j$(nproc)" CMAKE_BUILD_PARALLEL_LEVEL="$(nproc)"
makepkg -e --noconfirm
pkg=powerdevil-6.8.4-1.1-x86_64.pkg.tar.zst
bsdtar -xOf "$pkg" usr/lib/qt6/plugins/plasma/applets/org.kde.plasma.battery.so > /tmp/battery.so
test -s /tmp/battery.so
cp "$pkg" "$src/"
cd "$src"
sha256sum "$pkg" > SHA256SUMS
