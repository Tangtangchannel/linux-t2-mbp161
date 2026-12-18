# linux-t2-mbp161-tty-cjk

在 **tty2–tty6** 上显示中文的插件包（底座：kmscon）。纯配置/脚本，不重编内核。

## 为什么不是内核字体

内核 fbcon 的字体表上限是 **512 字形**：

```c
// drivers/tty/vt/vt.c (7.2.3, mainline 7.4-rc7 相同)
#define max_font_glyphs 512
...
if (op->charcount > max_font_glyphs)
        return -EINVAL;
```

`setfont` 塞中文 PSF 字体这条路在 7.x 上不可能成立。中文只能交给用户态
控制台模拟器 —— Arch extra 里的 **kmscon**（支持全 Unicode/CJK、fontconfig
字体、xkb 布局、鼠标滚动）。

## 装了什么

| 文件 | 作用 |
|---|---|
| `/usr/bin/tty-cjk` | `on` / `off` / `status` / `preview` |
| `/etc/kmscon/kmscon.conf` | kmscon 10.x 配置：`gpus=primary`、`font-engine=pango`、`font-name=DejaVu Sans Mono, Noto Sans Mono CJK SC`、`font-size=24` |
| `/usr/share/tty-cjk/kmscon.toml` | kmscon 11+ 的 TOML 模板（`tty-cjk on` 检测到 11+ 自动迁移） |
| `/etc/systemd/system/kmsconvt@.service.d/timeout.conf` | `TimeoutStopSec=5`：kmscon 10.1.0 在没激活过的 VT 上不理 SIGTERM，不加这个 `tty-cjk off` 每个 VT 要等 90 秒 |

## 用法

```sh
sudo pacman -U linux-t2-mbp161-tty-cjk-<ver>-any.pkg.tar.zst
sudo tty-cjk on        # 启用 kmsconvt@tty2..tty6（tty1 留给桌面）
tty-cjk status
sudo tty-cjk preview tty2 8   # 切到 tty2 看 8 秒再切回
sudo tty-cjk off       # 还原 agetty
```

之后 `Ctrl+Alt+F2`…`F6` 就是 kmscon 中文控制台，`Ctrl+Alt+F1` 回桌面。

## 设计要点 / 坑

- **`gpus=primary` 必须写**（默认是 `all`）。kmscon 10.1.0 的判定
  （`src/uterm/monitor.c: is_drm_primary()`）：PCI 设备看 `boot_vga==1`，
  platform 设备（不在 USB 下）一律算 primary。本机：
  - `card0` appletbdrm（Touch Bar，USB→PCI `04:00.1` T2 Bridge，无 `boot_vga`）→ 非 primary
  - `card1` i915（PCI `00:02.0`，`boot_vga=1`）→ **primary** ✅
  - `card2` amdgpu（PCI `03:00.0`，`boot_vga=0`）→ 非 primary

  写 `all` 会打开 amdgpu 做 modeset（点亮外接口、挡 runtime idle，抵消
  yuters 0002），还会把 Touch Bar 拉进来。
- **10.x 用 `font-engine=pango`**：10.1.0 的 freetype 引擎挂了
  monospace-only 的 fontconfig 过滤器（`_fc_monospace_font_filter_func`），
  Noto Sans Mono CJK 没有 `FC_SPACING` 会被滤掉；10.1.1 才修
  （"fallback to non-monospace fonts for uncovered languages"）。
- **11.x 换 TOML**：11.0 把配置改成 `/etc/kmscon/kmscon.toml`，旧
  `kmscon.conf` 不再读且 pango 引擎被移除（freetype 用未过滤的回退配置，
  CJK 正常）。`tty-cjk on` 会按 `kmscon --version` 自动迁移，避免升级后
  配置失效退回默认 `gpus=all`。
- **显式写 `Noto Sans Mono CJK SC`**：本机 `fc-match "monospace:lang=zh-cn"`
  会匹配到 `Noto Sans Mono CJK KR`（TTC 里排前面），韩式汉字字形不对。
- 不改全局 `/etc/fonts/conf.d`（ArchWiki 的 monospace 别名做法会影响所有
  程序），只在 kmscon 的 `font-name` 里列回退链。
- **开机日志流（fbcon）不受影响也不变中文**：那是内核控制台，512 字形限制
  照旧；而且本机 cmdline 是 `quiet splash` + plymouth，日志流本来就被盖住。
- **kmscon 没有输入法**：P1 只解决「看中文」。要打中文得在 kmscon 里跑
  `uim-fep` 或 AUR 的 `fcitx5-fbterm-git`（P2）。
- **不影响 hybrid 启动模式**：kmscon 不改 cmdline / 不碰 gmux / 不加载驱动，
  只在 tty2–6 活动时持有 i915 的 DRM master。`01-igpu`（`module_blacklist=amdgpu`）
  和 `02-hybrid` 两个启动项都能用。

## 实测记录（2026-12-18，MBP16,2 / 7.2.3-Watanare-T2 / 02-hybrid 启动项）

- `tty-cjk on` 之后切到 tty2：`journalctl -u kmsconvt@tty2` 出现
  `terminal: Resized terminal to 219x68` 和
  `Display pci-0000:00:02.0[eDP-1] with backend [drm2d] text renderer [bbulk] font engine [pango]`
  → 只拿了 i915 的 eDP-1，Touch Bar / amdgpu 都没碰。
- 在桌面会话里 `systemctl start` 后日志里会先报
  `Error: drm_shared: Cannot set drm master for /dev/dri/card1` +
  `cannot wake up video device`（KDE 还占着 master）；**切到该 VT 时会自动恢复**，
  实测切过去就正常渲染出登录提示，不用重启。
- 中文渲染：pango 引擎 + `DejaVu Sans Mono, Noto Sans Mono CJK SC`，
  `你好，世界！中文 TTY 测试 — 123 ABC` / `汉字：网络工程师 哈尔滨 数据通信`
  全角标点都正常，无豆腐块（kmsgrab 截图核对）。
- **10.1.0 的停机坑**：没被激活过的 `kmsconvt@ttyX` 实例卡在 `VT_WAITACTIVE`，
  不响应 SIGTERM，`systemctl stop` 要等满 90 秒 `stop-sigterm` 超时才 SIGKILL
  （10.1.1 已修：#603 "seat: don't use VT_WAITACTIVE"）。本包用
  `kmsconvt@.service.d/timeout.conf` 的 `TimeoutStopSec=5` + `tty-cjk off`
  批量并行 stop 规避。

![tty7 中文渲染实测](docs/tty7-cjk.png)

> 上图为 tty7 上临时 kmscon（`kmscon --vt=tty7 --no-switchvt -l -- /bin/bash -c '…'`）
> 的输出经 `ffmpeg -f kmsgrab -device /dev/dri/card1` 截取。
