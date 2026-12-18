#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
# Reusing the stable package would replace the recovery kernel and its preset.
info=$(makepkg --printsrcinfo)
grep -qx 'pkgbase = linux-t2-mbp161-amd-zen' <<< "$info" || { echo 'experimental package not isolated' >&2; exit 1; }
grep -Eq '^\s*pkgname = linux-t2-mbp161-amd-zen-headers$' <<< "$info"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Explicitly use a hybrid entry, never the iGPU-only global kernel cmdline.
cat > "$tmp/hybrid.conf" <<'ENTRY'
title Hybrid
efi /EFI/Arch/arch-linux-t2-mbp161.efi
options root=UUID=test rootflags=subvol=@ rw quiet splash apple_gmux.force_igd=1 zswap.max_pool_percent=25
ENTRY
bash tools/amd-direct.sh preview "$tmp/hybrid.conf" > "$tmp/preview"
grep -qx 'efi /EFI/Arch/arch-linux-t2-mbp161-amd-zen.efi' "$tmp/preview"
grep -qx 'options root=UUID=test rootflags=subvol=@ rw zswap.max_pool_percent=25 apple_gmux.force_dis=1 module_blacklist=i915' "$tmp/preview"
for arg in module_blacklist=amdgpu nomodeset amdgpu.modeset=0 apple_gmux.force_dis=0; do
    sed "s/ rw / rw $arg /" "$tmp/hybrid.conf" > "$tmp/bad"
    if bash tools/amd-direct.sh preview "$tmp/bad" 2>/dev/null; then exit 1; fi
done
if bash tools/amd-direct.sh preview /dev/null 2>/dev/null; then exit 1; fi
grep -q 'linux-v7.2.3-zen1.patch.zst$' <<< "$info"
if grep -q 'linux-v7.2.3-arch1.patch.zst' <<< "$info"; then
    echo 'Zen already carries the user namespace sysctl' >&2
    exit 1
fi
grep -qx 'title Arch Linux (MBP16,1 AMD Zen test)' "$tmp/preview"
echo 'Zen source, package isolation and boot options OK'
