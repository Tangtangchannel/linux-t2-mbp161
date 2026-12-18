# linux-t2-mbp161-amd-zen — Linux 7.2.3 with Zen 1, T2 plus yuters e77b03f
# hybrid patches 0001–0005 + AMD 0001–0004. Installs alongside both stable packages.
#
# Upstream packaging: NoaHimesaka1873/linux-t2-arch @ vendored (v7.2.3.arch1-1)
# Patches: yuters/mbp161-hybrid-graphics e77b03fe0902216a7544208f2988b4cd391423a1
# Do not use yuters main (Falcon / panel-on-AMD).

pkgbase=linux-t2-mbp161-amd-zen
pkgver=7.2.3.zen1
pkgrel=2
pkgdesc='Linux Zen for T2 Macs with BMQ, BBRv3 and MacBookPro16,1 AMD direct, trained UCLK and RA24'
url='https://github.com/zen-kernel/zen-kernel'
arch=(
  x86_64
)
license=(GPL-2.0-only)
makedepends=(
  bc
  binutils
  cpio
  gettext
  git
  glibc
  libelf
  libgcc
  openssl
  pahole
  perl
  python
  tar
  xxhash
  xz
  zlib
  zstd
)
options=(
  !debug
  !strip
)
_srcname=linux-${pkgver%.*}
_srctag=v${pkgver%.*}-${pkgver##*.}
T2_PATCH_HASH=1ed4126844013f7e6fb3c8b0347cf0c5d6f99ffa
source=(
  https://cdn.kernel.org/pub/linux/kernel/v${pkgver%%.*}.x/${_srcname}.tar.{xz,sign}
  $url/releases/download/$_srctag/linux-$_srctag.patch.zst{,.sig}

  # Zen already includes the userns sysctl. Do not stack the Arch patch.
  # t2linux Patches
  patches::git+https://github.com/t2linux/linux-t2-patches#commit=${T2_PATCH_HASH}

  # yuters e77b03f — applied AFTER t2linux (see prepare)
  yuters-0001-apple-gmux-switch-panel-mux-before-drm-binds.patch
  yuters-0002-amdgpu-skip-in-kernel-fbdev-on-gmux-hybrid.patch
  yuters-0003-amdgpu-dm-skip-ghost-edp.patch
  yuters-0004-pci-pm-s2idle-bypass-mbp161.patch
  yuters-0005-titan-ridge-type3-power-sequence.patch

  # AMD backports and opt-in panel routing, after the hybrid patches
  amd-0001-trained-uclk.patch
  amd-0002-ra24.patch
  amd-0003-dce-crossbar.patch
  amd-0004-gmux-direct.patch
)
source_x86_64=(config.x86_64)
validpgpkeys=(
  ABAF11C65A2970B130ABE3C479BE3E4300411886  # Linus Torvalds
  647F28654894E3BD457199BE38DBBDC86092693E  # Greg Kroah-Hartman
  83BC8889351B5DEBBB68416EB8AC08600F108CDF  # Jan Alexander Steffens (heftig)
)
sha256sums=('8ba259e8e7b13ec6ef0941c8a39ad90b24bd4a4d6c0010ba6bafb794550ecd03'
            'SKIP'
            '3fd7f807ee6325eaedffcd4e186e8c67f335cce973eb2d5c8eabd906846ad61b'
            'SKIP'
            'ccd8100efba229ff3cbe160e4aabd76d7c649086616d22898fcc58ca9c22dd96'
            '1b4b0553611305c99620571b42a8799d3f62bcfc7232bcbdcd1304c6c3cceda2'
            '0013d9db157f066c8d6f87566ee0e767bf525fdd6101cac9aa78945804d524c1'
            '941bcefd59069c29a27e07118f600b63b80d65cf4cb41e66d415a29b5f54e7ed'
            'ee5181ef36d464c67bcc22f96f68e63995ca3222c57a9ff6358997279e4398ab'
            '4c97cf2495d7a53c827836ef7ce3d6786274c3d79da23393a1cb05961e9562dd'
            'd72b55e4f8e1c3874d901f756c0e5f39b3daea65c6b46bac7dabea72c299ca47'
            '28be2212ad1113e101892d53975e643bdc5026da8dc7ea9d0821406df0859612'
            '3e32c0eac2b4c55ef62b4ff625946d8c6051f40559a15a45e6861a9d07ae4003'
            '0de14cc6002e7af9e9f67eb5cc6386c8b60c1d2c6889c335bf471cd66b305c74')
sha256sums_x86_64=('09bf2e22e995baf6a2c38079cfb5ad896d4e10aa47af60864c2dd36d5cb9e25c')
b2sums=('a1d10f1b4422f55c9c87fec0d319fd3dfaf8992f40f9c3d6da1d74e6e78ef220c24cdcd5b689070fb4a287070d1cb3659dc9ea79e5500027854f32c1326c67f7'
        'SKIP'
        'fab161a7f056dc4480f7272a6f648d62316506bbdf1cc587138ebdff860450db05a7b02c6ab12d1fb993a0d764abd08efb281c527a24b3e481ba8c04aabe7800'
        'SKIP'
        'e2184179a17b4c4ddaae1385b255491c5a2655fe5cda6e0d9e03dae45e15d271cd9ba67453a17a611f234560ddc2c4ba6db3f5e2b380711561b34848c8c202d5'
        'SKIP'
        'SKIP'
        'SKIP'
        'SKIP'
        'SKIP'
            '3192f4e07a53383a637752d81184a952ffc90df761608e8ae2121207c19b26b05490a1b377e8cf0b3d3caf0067b9e2c655ee7e8324fa3a0e2cc0f46c6b0a03c0'
            'b9fc9db24060bb9bc9448425582e1a30b3d0cf7b25a3fd2f2d7d511e91aa91bd912ef9a55084de208f4b763c8853c4ea2098d0e102c1c72d6407385457a4475c'
            '86c24f57a459975a04da09314b08365372028e925147db43221c742dd39c799f640b447c79a8749d9fd3e5745277cdb2768e865f850960c63fd82839722e3edb'
            'cbb6993d34826fed9252f52f355129b67e75448e85657dad8a4c1e91fa340cf02f1c63cbe5baf2ac448649bec570ede3de794ca316788ef8eea58124f7e986ea')
b2sums_x86_64=('da56ce9b2f28b75436c52afbc16913027796d98b467575920d82e15fb626689438e69cc07fedde77a96f2cb2ce10b510a873c43f43105ccec9a44e656b0624e1')

export KBUILD_BUILD_TIMESTAMP="$(date -Ru${SOURCE_DATE_EPOCH:+d @$SOURCE_DATE_EPOCH})"
export MAKEFLAGS="${MAKEFLAGS:--j6}"

prepare() {
  cd $_srcname

  echo "Setting version..."
  echo "-Watanare-T2" > localversion.10-codename
  echo "-$pkgrel" > localversion.20-pkgrel
  echo "${pkgbase#linux}" > localversion.30-pkgname

  # Keep upstream Zen first. Its EXTRAVERSION and userns sysctl replace Arch's.
  local patchfile
  patch --batch -F0 -Np1 < "$srcdir/linux-$_srctag.patch" || return 1
  for patchfile in "$srcdir"/patches/*.patch "$srcdir"/yuters-000*.patch; do
    echo "Applying ${patchfile##*/}..."
    patch --batch -Np1 < "$patchfile" || return 1
  done
  for patchfile in "${source[@]}"; do
    [[ $patchfile = amd-*.patch ]] || continue
    echo "Applying $patchfile..."
    patch --batch -F0 -Np1 < "$srcdir/$patchfile" || return 1
  done

  echo "Setting config..."
  cp ../config.$CARCH .config
  cat $srcdir/patches/extra_config >> .config
  # BMQ replaces the normal scheduler. BBR3 must be built in to be the TCP default.
  ./scripts/config --file .config --disable RUST --enable ZEN_INTERACTIVE \
    --enable USER_NS_UNPRIVILEGED \
    --enable SCHED_ALT --disable SCHED_PDS --enable SCHED_BMQ \
    --enable TCP_CONG_ADVANCED --enable TCP_CONG_BBR3 \
    --disable DEFAULT_CUBIC --enable DEFAULT_BBR3
  make olddefconfig
  local option
  for option in ZEN_INTERACTIVE=y USER_NS_UNPRIVILEGED=y PREEMPT_DYNAMIC=y \
      SCHED_ALT=y SCHED_BMQ=y TCP_CONG_BBR3=y DEFAULT_BBR3=y 'DEFAULT_TCP_CONG="bbr3"' \
      X86_INTEL_PSTATE=y TCP_CONG_CUBIC=y \
      HZ=1000 DRM_AMDGPU=m DRM_I915=m APPLE_GMUX=m T2BCE_VHCI=m; do
    grep -Fqx "CONFIG_$option" .config || { echo "Missing $option" >&2; return 1; }
  done
  diff -u ../config.$CARCH .config || :

  make -s kernelrelease > version
  [[ $(<version) == "${pkgver%.*}-${pkgver##*.}-Watanare-T2-$pkgrel${pkgbase#linux}" ]] || return 1
  echo "Prepared $pkgbase version $(<version)"
}

build() {
  cd $_srcname
  make all
  make -C tools/bpf/bpftool vmlinux.h feature-clang-bpf-co-re=1
}

_package() {
  pkgdesc="The $pkgdesc kernel and modules"
  depends=(
    coreutils
    initramfs
    kmod
  )
  optdepends=(
    "$pkgbase-headers: headers and scripts for building modules"
    'linux-firmware: firmware images needed for some devices'
    'wireless-regdb: to set the correct wireless channels of your country'
  )
  provides=(
    KSMBD-MODULE
    NTSYNC-MODULE
    VIRTUALBOX-GUEST-MODULES
    WIREGUARD-MODULE
  )
  # Do not conflict with, replace, or provide `linux` — stock linux-t2 stays.

  cd $_srcname
  local modulesdir="$pkgdir/usr/lib/modules/$(<version)"

  echo "Installing boot image..."
  install -Dm644 "$(make -s image_name)" "$modulesdir/vmlinuz"
  echo "$pkgbase" | install -Dm644 /dev/stdin "$modulesdir/pkgbase"

  echo "Installing modules..."
  ZSTD_CLEVEL=19 make INSTALL_MOD_PATH="$pkgdir/usr" INSTALL_MOD_STRIP=1 \
    DEPMOD=/doesnt/exist modules_install

  rm "$modulesdir"/build
}

_package-headers() {
  pkgdesc="Headers and scripts for building modules for the $pkgdesc kernel"
  depends=(
    binutils
    glibc
    libelf
    libgcc
    openssl
    pahole
    xxhash
    zlib
    zstd
  )

  cd $_srcname
  local builddir="$pkgdir/usr/lib/modules/$(<version)/build"

  local karch
  case $CARCH in
    x86_64) karch=x86 ;;
    *) echo "Unknown CARCH $CARCH"; exit 1 ;;
  esac

  echo "Installing build files..."
  install -Dt "$builddir" -m644 .config Makefile Module.symvers System.map \
    localversion.* version vmlinux tools/bpf/bpftool/vmlinux.h
  install -Dt "$builddir/kernel" -m644 kernel/Makefile
  install -Dt "$builddir/arch/$karch" -m644 arch/$karch/Makefile
  cp -t "$builddir" -a scripts
  ln -srt "$builddir" "$builddir/scripts/gdb/vmlinux-gdb.py"

  if [[ $(scripts/config -s CONFIG_HAVE_STACK_VALIDATION) = y ]]; then
    install -Dt "$builddir/tools/objtool" tools/objtool/objtool
  fi

  if [[ $(scripts/config -s CONFIG_DEBUG_INFO_BTF_MODULES) = y ]]; then
    install -Dt "$builddir/tools/bpf/resolve_btfids" tools/bpf/resolve_btfids/resolve_btfids
  fi

  echo "Installing headers..."
  cp -t "$builddir" -a include
  cp -t "$builddir/arch/$karch" -a arch/$karch/include
  install -Dt "$builddir/arch/$karch/kernel" -m644 arch/$karch/kernel/asm-offsets.s

  install -Dt "$builddir/drivers/md" -m644 drivers/md/*.h
  install -Dt "$builddir/net/mac80211" -m644 net/mac80211/*.h
  install -Dt "$builddir/drivers/media/i2c" -m644 drivers/media/i2c/msp3400-driver.h
  install -Dt "$builddir/drivers/media/usb/dvb-usb" -m644 drivers/media/usb/dvb-usb/*.h
  install -Dt "$builddir/drivers/media/dvb-frontends" -m644 drivers/media/dvb-frontends/*.h
  install -Dt "$builddir/drivers/media/tuners" -m644 drivers/media/tuners/*.h
  install -Dt "$builddir/drivers/iio/common/hid-sensors" -m644 drivers/iio/common/hid-sensors/*.h

  echo "Installing KConfig files..."
  find . -name 'Kconfig*' -exec install -Dm644 {} "$builddir/{}" \;

  echo "Installing unstripped VDSO..."
  make INSTALL_MOD_PATH="$pkgdir/usr" vdso_install \
    link=

  echo "Removing unneeded architectures..."
  local arch
  for arch in "$builddir"/arch/*/; do
    [[ $arch = */$karch/ ]] && continue
    echo "Removing $(basename "$arch")"
    rm -r "$arch"
  done

  echo "Removing documentation..."
  rm -r "$builddir/Documentation"

  echo "Removing broken symlinks..."
  find -L "$builddir" -type l -printf 'Removing %P\n' -delete

  echo "Removing loose objects..."
  find "$builddir" -type f -name '*.o' -printf 'Removing %P\n' -delete

  echo "Stripping build tools..."
  local file
  while read -rd '' file; do
    case "$(file -Sib "$file")" in
      application/x-sharedlib\;*)
        strip -v $STRIP_SHARED "$file" ;;
      application/x-archive\;*)
        strip -v $STRIP_STATIC "$file" ;;
      application/x-executable\;*)
        strip -v $STRIP_BINARIES "$file" ;;
      application/x-pie-executable\;*)
        strip -v $STRIP_SHARED "$file" ;;
    esac
  done < <(find "$builddir" -type f -perm -u+x ! -name vmlinux -print0)

  echo "Stripping vmlinux..."
  strip -v $STRIP_STATIC "$builddir/vmlinux"

  echo "Adding symlink..."
  mkdir -p "$pkgdir/usr/src"
  ln -sr "$builddir" "$pkgdir/usr/src/$pkgbase"
}

pkgname=(
  "$pkgbase"
  "$pkgbase-headers"
)
for _p in "${pkgname[@]}"; do
  eval "package_$_p() {
    $(declare -f "_package${_p#$pkgbase}")
    _package${_p#$pkgbase}
  }"
done

# vim:set ts=8 sts=2 sw=2 et:
