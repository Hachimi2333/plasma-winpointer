# Plasma WinPointer

在 **Ubuntu / KDE Plasma 6 Wayland** 上原生复刻 **Windows 11 桌面指针弹道状态机**（含 1–20 档指针速度、提高指针精确度 EPP 开关），同时**完整保留游戏 Raw Input（Wayland `zwp_relative_pointer_v1` 与 XWayland `XI_RawMotion`）**的原生 KWin 插件 + Kirigami QML 控制面板 + 轻量 CLI。

## 架构概览

1. **`plasma_winpointer_kwin.so`**（原生 KWin C++ 插件）
   - 位于 `/usr/lib/x86_64-linux-gnu/qt6/plugins/kwin/plugins/plasma_winpointer_kwin.so`。
   - 通过受保护的 x86-64 ELF 导入表事务捕获逐份未合并的 `libinput` 报告，使用冻结的 Windows 11 Q16.16 定点引擎（来自 `windows-pointer-linux`）按 **Wayland 逻辑空间 96 DPI** 计算加速位移，消除 HiDPI（125%/150%/200%）双重缩放。
   - **双通道分离重放**：桌面与游戏 2D 菜单光标走 Windows 11 加速位移，游戏 3D Raw Input 通道原样透传未加速硬件 counts；内置 `ZeroRawFilter`（加速输出为 0 时仍补发非零 raw）与逐报告 `processFrame`（防止 XWayland 吞帧）。
   - 在 Session D-Bus 上暴露 `/org/kde/KWin/PlasmaWinPointer`（接口 `top.hachimi2333.PlasmaWinPointer1`）。
2. **`plasma-winpointer-session.service`**（`systemd --user` 安全启动门控与加载器）
   - 启动前核对 `/usr/share/plasma-winpointer/compatibility.json`、系统 `dpkg` 中 `kwin-wayland`/`libkwin6` 版本、`/usr/lib/x86_64-linux-gnu/libkwin.so.6` 与 `/usr/bin/kwin_wayland` 的 SHA-256，并在插件工厂内校验进程内 ELF GNU Build ID。
   - 首次安装校验通过后立即热加载生效；KWin 更新或升级覆盖已驻留旧模块时自动拦截并弹出桌面通知。
3. **`plasma-winpointer`**（Kirigami QML 桌面控制面板）
   - 提供「设置 / 设备 / 诊断」三页桌面面板、草稿编辑与显式「应用 / 撤销修改」、未保存关闭确认、外部编辑冲突检测、4096 条内存逐报告 trace 录制与诊断 JSON 导出。
4. **`plasma-winpointer-ctl`**（轻量 CLI，不依赖 Qt Gui / QML）
   - 支持 `status`、`doctor`、`enable|disable [--temporary]`、`config get|set`、`devices [include|exclude ID]`、`diagnostics`、`reset-state`、`raw-probe wayland|x11`。

## 常用命令

```bash
# 打开 Kirigami 桌面控制面板
plasma-winpointer

# 查看运行状态与健康诊断
plasma-winpointer-ctl status
plasma-winpointer-ctl doctor

# 启停与参数设置（--temporary 仅影响当前会话）
plasma-winpointer-ctl enable
plasma-winpointer-ctl disable --temporary
plasma-winpointer-ctl config set pointer-speed 10/20
plasma-winpointer-ctl config set enhance-pointer-precision on

# 原始输入实时探针（验证游戏 Raw Input）
plasma-winpointer-ctl raw-probe wayland
plasma-winpointer-ctl raw-probe x11
```

## 构建 `.deb` 与安装（Ubuntu / Kubuntu x86_64 / KWin 6.7–6.8）

```bash
# 安装构建与测试依赖
sudo apt install -y \
  g++ cmake ninja-build pkg-config dpkg-dev extra-cmake-modules \
  kwin-dev qt6-base-dev qt6-declarative-dev \
  libkf6config-dev libkf6coreaddons-dev libkf6windowsystem-dev \
  libwayland-dev libwayland-bin wayland-protocols libinput-dev \
  libudev-dev libsystemd-dev libxkbcommon-dev libdrm-dev libepoxy-dev \
  libx11-dev libxi-dev libgtest-dev qml6-module-qtquick-dialogs

# 一键编译、运行全套 CTest 并打包 .deb
./scripts/build-deb.sh

# 安装 .deb（首次安装校验通过后自动热加载生效，无需注销）
sudo apt install -y ./build/plasma-winpointer_1.0.0_amd64.deb

# 卸载（自动安全恢复 KWin 原生输入并卸载模块）
sudo apt remove plasma-winpointer
```

> 当系统通过 `apt` 更新了 `kwin-wayland` / `libkwin6` 时，模块会自动拒绝加载并弹出桌面通知；只需重新运行 `./scripts/build-deb.sh` 并 `sudo apt install ./build/plasma-winpointer_1.0.0_amd64.deb` 即可恢复兼容。

## 许可证与致谢

- 本项目原创代码基于 [MIT License](LICENSE) 发布。
- 冻结的 Windows 11 指针算法引擎（[pointer_engine.hpp](src/core/pointer_engine.hpp)、[pointer_engine.cpp](src/core/pointer_engine.cpp)）与上游参考模型测试源自 [`windows-pointer-linux`](https://github.com/junaga/windows-pointer-linux)（提交 `0bdd644d420737a7aea506e252fc5e12db34c599`），遵循 **BSD 3-Clause License**，详见 [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) 与 [LICENSES/BSD-3-Clause-windows-pointer-linux.txt](LICENSES/BSD-3-Clause-windows-pointer-linux.txt)。
