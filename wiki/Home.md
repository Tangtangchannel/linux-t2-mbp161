# linux-t2-mbp161

`linux-t2-mbp161` 是面向 Apple T2 Mac 的 Arch Linux 内核包，当前重点支持
MacBookPro16,1（2019 16 英寸 A2141）的混合显卡和睡眠唤醒场景。

项目基于 `linux-t2` / Watanare 7.2.3 架构，并叠加 `yuters` 为
MacBookPro16,1 提供的 Intel-primary 补丁。内核包不会提供或替换
普通 `linux` 包；应保留 stock `linux-t2` 作为回退内核。

## 页面导航

- [安装与升级](安装与升级)
- [补丁说明](补丁说明)
- [构建与发布](构建与发布)
- [中文 TTY](中文-TTY)
- [故障排查](故障排查)

## 项目组成

| 部分 | 说明 |
|---|---|
| `PKGBUILD` | 编译内核、模块和 headers；应用 T2 与 MBP16,1 补丁 |
| `config.x86_64` | 内核配置基线 |
| `yuters-0001` 至 `0005` | Apple gMUX、AMD、s2idle 和 Titan Ridge 补丁 |
| `tty-cjk/` | kmscon 中文控制台插件包，不重编内核 |
| `.github/workflows/build.yml` | 主分支内核构建、Artifact 与 Release |
| `.github/workflows/tty-cjk.yml` | tty-cjk 独立构建与发布 |

## 快速安装

```sh
sudo pacman -Syu
sudo pacman -U <下载的-linux-t2-mbp161-pkg包>
sudo pacman -U <下载的-linux-t2-mbp161-headers包>
sudo mkinitcpio -P
sudo reboot
```

完整步骤见[安装与升级](安装与升级)。修改或新增启动项前应保留 stock
`linux-t2` 可启动记录。
