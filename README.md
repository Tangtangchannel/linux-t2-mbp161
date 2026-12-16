# linux-t2-mbp161

Arch kernel package for **T2 Macs** with the **MacBookPro16,1 (2019 16" A2141)**
hybrid-graphics / s2idle patches, built automatically on GitHub Actions.

- Base: stock `linux-t2` packaging from [NoaHimesaka1873/linux-t2-arch](https://github.com/NoaHimesaka1873/linux-t2-arch) (Watanare, `7.2.3.arch1-1` — the base the yuters patches were made against)
- Patches: [yuters/mbp161-hybrid-graphics](https://github.com/yuters/mbp161-hybrid-graphics) `e77b03f` 0001–0005 (applied after the t2linux patch set)
  - 0001 apple-gmux: switch panel mux before drm binds
  - 0002 amdgpu: skip in-kernel fbdev on gmux hybrid
  - 0003 amdgpu: dm: skip ghost eDP
  - 0004 pci: pm: s2idle bypass mbp161
  - 0005 titan ridge type3 power sequence

## Build

Push to `main` (or run the workflow manually). The build runs `makepkg` inside
an `archlinux:latest` container and publishes the `.pkg.tar.zst` files as a
GitHub **Release** (and as a workflow artifact).

## Install

```sh
sudo pacman -U https://github.com/Tangtangchannel/linux-t2-mbp161/releases/download/<tag>/linux-t2-mbp161-<ver>-x86_64.pkg.tar.zst
```

The package does **not** provide/replace `linux`: stock `linux-t2` stays
installed as fallback.

## Labels

`linux-t2-mbp161` is installed as kernel id `t2-mbp161` (mkinitcpio preset
`linux-t2-mbp161.preset`, UKI `/efi/EFI/Linux/arch-linux-t2-mbp161.efi`).
