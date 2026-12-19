#!/usr/bin/bash
# One-shot experimental UKI. Recreate after changing the kernel package.
set -Eeuo pipefail
export PATH=/usr/bin:/usr/sbin LC_ALL=C
umask 077
die() { echo "$*" >&2; exit 1; }
options() {
    local -a input output=()
    local word direct=0 blacklist=0
    read -ra input <<< "$1"
    for word in "${input[@]}"; do
        case $word in
            apple_gmux.force_dis=1) direct=$((direct+1));;
            module_blacklist=i915) blacklist=$((blacklist+1)); word=i915.disable_display=1;;
            *blacklist*|apple_gmux.*|i915.*|nomodeset|amdgpu.modeset=0) return 1;;
        esac
        output+=("$word")
    done
    (( direct == 1 && blacklist == 1 )) || return 1
    printf '%s\n' "${output[*]}"
}
if [[ ${1:-} == --options ]]; then options "$2"; exit; fi
cd "$(dirname "$(realpath "$0")")"
src=$PWD
pkg=linux-t2-mbp161-amd-zen
rel=$(uname -r)
dir=/usr/lib/modules/$rel
old=/efi/loader/entries/05-amd-zen.conf
menu=/efi/loader/entries/06-amd-assist.conf
image=/EFI/Arch/arch-$pkg-assist.efi
tool=/usr/local/bin/t2-gpu
[[ $(< /sys/class/dmi/id/product_name) == MacBookPro16,1 ]]
[[ $(< /sys/bus/pci/devices/0000:00:02.0/device) == 0x3e9b ]]
[[ $(< /sys/bus/pci/devices/0000:03:00.0/device) == 0x7340 ]]
[[ $(< "$dir/pkgbase") == "$pkg" && -x "$src/t2-gpu" ]]
[[ $(findmnt -rn -M /efi -o FSTYPE) == vfat && -f /efi/loader/loader.conf ]]
[[ $(df -B1 --output=avail /efi | tail -1) -gt 402653184 ]]
[[ ! -e /var/lib/pacman/db.lck ]]
for file in "$menu" "$menu.new" "/efi$image" "/efi$image.new" "$tool"; do
    [[ ! -e $file && ! -L $file ]] || die "已存在，不覆盖 $file"
done
cmp "$dir/vmlinuz" "/boot/vmlinuz-$pkg"
baseline=$(cat "/etc/kernel/$pkg.cmdline")
[[ $(awk '$1=="options" {$1="";sub(/^ /,"");print}' "$old") == "$baseline" ]]
[[ $(awk '$1=="efi" {print $2}' "$old") == /EFI/Arch/arch-$pkg.efi ]]
opts=$(options "$baseline")
modinfo -p i915 | grep '^disable_display:' >/dev/null
printf 'AMD direct + Intel render only\n%s\n' "$opts"
if [[ ${1:-} == --check ]]; then exit 0; fi
[[ ${1:-} == --install && $EUID == 0 ]] || die 'Use --check or run --install as root'
tmp=$(mktemp -d /var/tmp/t2assist.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
install -m755 "$src/t2-gpu" t2-gpu
sha256sum /efi/loader/loader.conf /efi/loader/entries/* /efi/EFI/Arch/*.efi "/etc/kernel/$pkg.cmdline" "/etc/mkinitcpio.d/$pkg.preset" > before
/usr/local/sbin/t2-backup-efi
printf '%s\n' "$opts" > cmdline
printf 'source /etc/mkinitcpio.d/%s.conf\nMODULES+=(i915)\n' "$pkg" > config
mkinitcpio -k "$rel" --kernelimage "$dir/vmlinuz" -c "$tmp/config" --cmdline "$tmp/cmdline" -U "$tmp/new.efi"
objcopy --dump-section .cmdline=embedded --dump-section .linux=linux --dump-section .initrd=initrd new.efi check.efi
cmp linux "$dir/vmlinuz"
python3 -c 'from pathlib import Path; import sys; sys.exit(Path("embedded").read_bytes().rstrip(b"\x00 \n") != Path("cmdline").read_bytes().strip())'
lsinitcpio "$tmp/initrd" > modules
for mod in t2bce_vhci hid-apple uas usb-storage amdgpu apple-gmux i915; do
    grep -F "/lib/modules/$rel/" modules | grep -F "/$mod.ko" >/dev/null || die "启动镜像缺少 $mod"
done
sha256sum -c before
printf 'title    4) Arch Linux: AMD Zen + Intel Assist (test)\nefi      %s\noptions  %s\n' "$image" "$opts" > entry
cp --update=none-fail new.efi "/efi$image.new"
cmp new.efi "/efi$image.new"
cp --update=none-fail entry "$menu.new"
cmp entry "$menu.new"
mv --update=none-fail "/efi$image.new" "/efi$image"
sync -f "/efi$image"
cp --update=none-fail t2-gpu "$tool"
chmod 755 "$tool"
mv --update=none-fail "$menu.new" "$menu"
sync -f "$menu"
sha256sum -c before
echo 'GPU_ASSIST_BOOT_OK'
