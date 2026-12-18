#!/usr/bin/env bash
# Build a separate UKI from the installed experimental package. Never change the default.
set -euo pipefail
die() { echo "$*" >&2; exit 1; }
efi=/EFI/Arch/arch-linux-t2-mbp161-amd-zen.efi
entry=/efi/loader/entries/05-amd-zen.conf
pkg=linux-t2-mbp161-amd-zen

read_options() {
    local -a lines args
    local opt root=0
    [[ -f $1 ]] || die "Missing hybrid entry: $1"
    mapfile -t lines < <(awk '$1 == "options" {sub(/^[[:space:]]*options[[:space:]]+/, ""); print}' "$1")
    (( ${#lines[@]} == 1 )) || die 'Expected exactly one options line'
    read -ra args <<< "${lines[0]}"
    opts=()
    for opt in "${args[@]}"; do
        case $opt in
            quiet|splash|apple_gmux.force_igd=[01]|apple-gmux.force_igd=[01]) continue ;;
            *\"*|*\'*|*\\*|--|nomodeset|*blacklist=*|amdgpu.modeset=*|apple?gmux.*|video=*|i915.*)
                die "Review incompatible or quoted boot option: $opt" ;;
            root=?*) root=1 ;;
        esac
        opts+=("$opt")
    done
    (( root )) || die 'Missing root device'
    opts+=(apple_gmux.force_dis=1 module_blacklist=i915)
}
print_entry() {
    printf 'title Arch Linux (MBP16,1 AMD Zen test)\nefi %s\noptions %s\n' "$efi" "${opts[*]}"
}
case ${1:-} in
    preview) read_options "${2:-/efi/loader/entries/02-hybrid.conf}"; print_entry; exit ;;
    stage) read_options /efi/loader/entries/02-hybrid.conf ;;
    *) die "Usage: bash $0 preview [hybrid.conf] | stage" ;;
esac

(( EUID == 0 )) || die 'Staging requires root'
mountpoint -q /efi || die '/efi is not mounted'
[[ -d /efi/EFI/Arch && -d /efi/loader/entries ]] || die 'Unexpected ESP layout'
[[ ! -e /efi$efi && ! -e $entry ]] || die 'Refusing to overwrite an existing test image or entry'
[[ $(</sys/class/dmi/id/product_name) == MacBookPro16,1 ]] || die 'Unexpected Mac model'
pci=/sys/bus/pci/devices/0000:03:00.0
[[ $(<"$pci/vendor") == 0x1002 && $(<"$pci/device") == 0x7340 &&
   $(<"$pci/subsystem_vendor") == 0x106b && $(<"$pci/subsystem_device") == 0x0210 &&
   $(<"$pci/revision") == 0x43 ]] || die 'Unexpected Radeon board'
kernels=(/usr/lib/modules/*-t2-mbp161-amd-zen/vmlinuz)
(( ${#kernels[@]} == 1 )) && [[ -f ${kernels[0]} ]] || die "Install one $pkg package first"
dir=${kernels[0]%/*}
[[ $(<"$dir/pkgbase") == "$pkg" ]] || die 'Unexpected kernel package'
modinfo -k "${dir##*/}" -p apple_gmux | grep '^force_dis:' >/dev/null || die 'GMUX patch missing'
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
printf '%s\n' "${opts[*]}" > "$tmp/cmdline"
print_entry > "$tmp/entry"
mkinitcpio -k "${dir##*/}" --kernelimage "$dir/vmlinuz" --cmdline "$tmp/cmdline" -U "$tmp/test.efi"
objcopy --dump-section .cmdline="$tmp/embedded" --dump-section .linux="$tmp/linux" \
    "$tmp/test.efi" "$tmp/copy.efi"
cmp "$dir/vmlinuz" "$tmp/linux"
[[ $(tr -d '\000' < "$tmp/embedded") == "${opts[*]}" ]] || die 'UKI command line mismatch'
# Copy the complete image before making it selectable. Never touch bootctl defaults.
cp --update=none-fail "$tmp/test.efi" "/efi$efi"
cmp "$tmp/test.efi" "/efi$efi"
cp --update=none-fail "$tmp/entry" "$entry"
echo "Staged $entry. Select it manually once. Default unchanged."
