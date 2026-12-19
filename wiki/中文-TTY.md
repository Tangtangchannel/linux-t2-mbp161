# 中文 TTY

内核 fbcon 的字体表上限是 512 字形，因此无法直接加载完整中文
PSF 字体。`linux-t2-mbp161-tty-cjk` 使用用户态的 kmscon，在 tty2–tty6
提供 CJK 控制台。

## 安装插件

```sh
sudo pacman -U linux-t2-mbp161-tty-cjk-<ver>-any.pkg.tar.zst
sudo tty-cjk on
tty-cjk status
```

该包只接管 tty2–tty6，tty1 保留给桌面会话。

切换：

```text
Ctrl+Alt+F2 ... Ctrl+Alt+F6  中文 kmscon
Ctrl+Alt+F1                 桌面
```

## 常用命令

```sh
sudo tty-cjk on              # 启用默认 tty2–tty6
sudo tty-cjk on tty2 tty3    # 只启用指定 VT
tty-cjk status               # 查看版本、配置和状态
sudo tty-cjk preview tty2 8  # 在 tty2 预览 8 秒后切回
sudo tty-cjk off             # 停用并还原 agetty
```

预览和状态命令不重编内核。

## 配置规则

- 只使用 i915 DRM：配置为 `gpus=primary`
- 不主动选中 amdgpu 外接口
- 不主动接管 Touch Bar 的 appletbdrm
- 不修改 `/etc/fonts/conf.d`
- 不修改启动项、gmux 或内核模块加载策略
- kmscon 10.x 使用 `/etc/kmscon/kmscon.conf`
- kmscon 11+ 使用 `/etc/kmscon/kmscon.toml`

`tty-cjk on` 会根据已安装 kmscon 主版本选择或迁移配置。

## 字体

插件依赖：

- `kmscon`
- `pango`
- `fontconfig`
- `ttf-dejavu`
- `noto-fonts-cjk`

kmscon 10.x 推荐字体链：

```text
DejaVu Sans Mono
Noto Sans Mono CJK SC
```

## 已知限制

- 当前解决的是中文显示，不提供完整输入法体验。
- 开机 fbcon 日志仍受 512 字形限制，不会因插件而变成中文。
- 桌面占用 DRM master 时切换到 kmscon 后可能短暂无法显示，切换到
  对应 VT 后通常会恢复。
- kmscon 停止超时问题由包内 timeout 配置和批量停止逻辑规避。
