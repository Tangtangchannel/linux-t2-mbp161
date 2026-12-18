# MacBookPro16,1 · Zen + BMQ + BBRv3 · AMD 内屏直连实验版

此分支构建独立的 `linux-t2-mbp161-amd-zen` 和 `linux-t2-mbp161-amd-zen-headers`。基于 [Linux 7.2.3-zen1](https://github.com/zen-kernel/zen-kernel/releases/tag/v7.2.3-zen1)、T2 补丁和 [yuters e77b03f](https://github.com/yuters/mbp161-hybrid-graphics/tree/e77b03fe0902216a7544208f2988b4cd391423a1)，保留 Intel 和 Hybrid 的原有逻辑。实验分支只上传 Actions 构建产物。尚未通过真机冷启动、游戏及睡眠验证。

## Zen 版本

在干净的 Linux 7.2.3 上应用完整 Zen 官方补丁，再按顺序应用 T2、yuters 和 AMD 补丁。Zen 已含用户命名空间开关并设置内核版本后缀，故不重复叠加 Arch 的同类修改。保留原来的用户命名空间策略。

从 `7.2.3.zen1-2` 起，普通任务使用 BMQ 调度。保留 Zen Interactive、动态抢占、1000 Hz 和 Intel P-state。BMQ 在编译时选定，本版不提供 EEVDF、PDS、sched_ext 或自动进程分组。需要 EEVDF 时可启动原 AMD 版。

BBRv3 内建，默认用于新建 TCP 连接，算法名称为 `bbr3`。无需加载模块或添加 sysctl 文件。保留 CUBIC 以便对照测试。系统或网络命名空间的设置可以覆盖内核默认值。此变更不改变 UDP 的传输行为。

CI 检查最终 headers 包中的配置，并将其作为 `kernel.config` 随包上传。请确认选用带 `bmq-bbr3` 的构建产物。比较游戏帧时间和功耗时，请让两个内核使用相同的 GPU DPM 策略。

## 改动

- [T2 7004](https://github.com/t2linux/linux-t2-patches/blob/53a07aa1d83fc2e4f7d748f2902ff66185324006/7004-drm-amd-pm-use-the-VBIOS-trained-UCLK-levels-on-the-MacBookPro16-1.patch) 从 VBIOS 读取显存训练频率，适用于 Apple 0210 和 020f。目标板预期为 95/496/598/736 MHz。
- 回移 [RGBA8888](https://github.com/torvalds/linux/commit/7e3c6322940e13f6630d7cfdc5834f4e69cff4f7) 和 [DCE 通道映射](https://github.com/torvalds/linux/commit/3024a6cb596a5ee5303d8516af8a13260b4a412a)。省略 7.2.3 中不存在的三个 DCN 5/6 文件。目标是消除 KWin 使用 RA24 时的模式设置失败。黑屏原因仍需实测。
- `apple_gmux.force_dis=1` 在 DRM 探测前选择内置 5300M，仅匹配 MacBookPro16,1、0000:03:00.0、1002:7340、106b:0210、rev 43。若已接在 AMD，保留固件帧缓冲。显式 `force_igd=1` 优先，默认仍走 Intel。沿用标准 AMD 固件，无需 Falcon。
- 实验启动项额外设置 `module_blacklist=i915`，只让 AMD 驱动桌面显示。Intel PCI 设备仍可见，未承诺物理断电。不要把该参数放进全局配置。

## 在目标设备试用

需要 Arch、systemd-boot、挂载于 `/efi` 的 ESP 和可用的 `02-hybrid.conf`。先确认原来的 01、02 都能启动。首次测试应保存工作，接通电源并断开外屏，以免外屏掩盖内屏故障。保留能使用的原内核与键盘恢复路径。

解压本分支 Actions artifact 后，在解压目录执行。也可从仓库用普通用户运行 `bash tests/amd-direct.sh` 和 `makepkg -s` 本地构建，本地构建无需第一行校验清单。

```sh
sha512sum -c SHA512SUMS
bash tools/amd-direct.sh preview
sudo pacman -U ./linux-t2-mbp161-amd-zen-[0-9]*-x86_64.pkg.tar.zst
sudo bash tools/amd-direct.sh stage
```

如需 DKMS，再安装同一构建的 headers。脚本沿用 Hybrid 的根分区参数，去掉 quiet、splash 和 Intel 强制路由。它会将同一命令行写入 UKI 与独立菜单项，校验 UKI 内核和参数，拒绝覆盖已有文件。它不会修改默认项、自动重启或更新旧实验镜像。该脚本面向这台机器的简单命令行，遇到引号或其他显示相关参数会停止。内核若更新，需要重新生成匹配的 UKI。

重启时手动选择 **Arch Linux (MBP16,1 AMD Zen test)** 一次。若黑屏，通过原启动菜单选 01 或 02 恢复。保留故障启动日志，回到其他内核后将下方 `-b` 改成对应的 `-b -1` 或启动 ID。

## 验收

```sh
uname -r
zgrep -E '^CONFIG_(ZEN_INTERACTIVE|PREEMPT_DYNAMIC|HZ|X86_INTEL_PSTATE|SCHED_ALT|SCHED_BMQ|TCP_CONG_BBR3|DEFAULT_BBR3|DEFAULT_TCP_CONG)=' /proc/config.gz
sysctl net.ipv4.tcp_congestion_control net.ipv4.tcp_available_congestion_control
journalctl -k -b -g 'AMD direct panel|UCLK level|SMU|RA24|ring.*timeout|GPU reset'
grep -H . /sys/class/drm/card*-eDP-*/{status,enabled}
readlink -f /sys/class/drm/card*-eDP-*/device
cat /sys/bus/pci/devices/0000:03:00.0/{pp_dpm_mclk,power_dpm_force_performance_level}
lsmod | grep -E 'amdgpu|i915'
```

确认 `CONFIG_SCHED_BMQ=y`，且 `net.ipv4.tcp_congestion_control` 为 `bbr3`。若 `CONFIG_DEFAULT_TCP_CONG="bbr3"` 但运行时算法不同，请检查 sysctl 覆盖项。

确认内核名以 `-t2-mbp161-amd-zen` 结尾，内部 AMD eDP 为 connected 且 enabled，i915 未加载，能看到登录界面与 Plasma，亮度可调，且无 RA24 或 SMU 超时。先检查是否有 udev 规则将 DPM 设成 low，脚本不修改现有电源策略。之后分别验证外接显示、重复冷启动、游戏负载和睡眠恢复。仅测通编译或单次桌面不能代表稳定。

## 回退

从原来的 01 或 02 启动。只删除本脚本新增的 `/efi/loader/entries/05-amd-zen.conf` 和 `/efi/EFI/Arch/arch-linux-t2-mbp161-amd-zen.efi`，再用 `pacman -R` 移除实验包和已安装的实验 headers。不要删除原来的内核或 EFI 文件。

[原版构建说明和 TTY 中文插件](https://github.com/Tangtangchannel/linux-t2-mbp161/tree/main)仍在 main。TTY 插件原先面向 Intel，未在本模式验证。
