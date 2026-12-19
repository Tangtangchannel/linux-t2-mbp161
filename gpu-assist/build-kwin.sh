#!/usr/bin/bash
set -euo pipefail
cd "$(dirname "$(realpath "$0")")"
src=$PWD
python3 test_gpu.py
bash test-boot.sh
g++ -std=c++20 -Wall -Wextra -Werror test-trial.cpp -o /tmp/kwin-test-trial
/tmp/kwin-test-trial
git clone --depth 1 --branch 6.8.4-2 https://gitlab.archlinux.org/archlinux/packaging/packages/kwin.git /tmp/kwin-arch
cd /tmp/kwin-arch
# Pin Arch packaging to the .BUILDINFO of the original signed 6.8.4-2 package.
echo '2691b925e17d566d8738c6c60cb95ae5f029e442a3c6800d4b69c8522a856217  PKGBUILD' | sha256sum -c -
for key in keys/pgp/*.asc; do
    [[ ! -f "$key" ]] || gpg --import "$key"
done
while read -r fingerprint; do
    if ! gpg --list-keys "$fingerprint" >/dev/null 2>&1; then
        gpg --keyserver hkps://keyserver.ubuntu.com --recv-keys "$fingerprint"
    fi
done < <(makepkg --printsrcinfo | awk '$1=="validpgpkeys"{print $3}')
# Keep Arch dependency resolution, source integrity checks and existing patches.
printf '\npkgrel=2.1\noptions+=(!lto !debug)\n' >> PKGBUILD
makepkg -so --noconfirm
folder=$(find "$PWD/src" -path '*/src/compositor.cpp' -print -quit)
test -n "$folder"
project=$(dirname "$(dirname "$folder")")
patch -d "$project" --fuzz=0 -p1 < "$src/kwin-6.8.4.patch"
install -m644 "$src/gputrial.h" "$project/src/gputrial.h"
export MAKEFLAGS="-j$(nproc)" CMAKE_BUILD_PARALLEL_LEVEL="$(nproc)"
makepkg -e --noconfirm
pkg=$(find . -maxdepth 1 -name 'kwin-6.8.4-2.1-x86_64.pkg.tar.zst' -print -quit)
test -s "$pkg"
bsdtar -xOf "$pkg" usr/share/dbus-1/interfaces/org.kde.kwin.Compositing.xml > /tmp/installed.xml
grep -q 'tryPrimaryGpu' /tmp/installed.xml
grep -q 'confirmPrimaryGpu' /tmp/installed.xml
cp "$pkg" "$src/"
cd "$src"
sha256sum *.pkg.tar.zst > SHA256SUMS
