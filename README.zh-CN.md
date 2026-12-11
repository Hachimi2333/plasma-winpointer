<p align="center">
  <img src="packaging/icons/plasma-winpointer.svg" width="112" height="112" alt="Plasma WinPointer">
</p>

<h1 align="center">Plasma WinPointer</h1>

<p align="center">在 KDE Plasma 6 Wayland 上原生复刻 Windows 11 指针弹道，同时完整保留游戏原始输入（Raw Input）。</p>

<p align="center"><a href="README.md">English</a> | <strong>简体中文</strong></p>

<p align="center">
  <a href="#核心特性">特性</a> |
  <a href="#安装">安装</a> |
  <a href="#使用">使用</a> |
  <a href="#构建与测试">构建与测试</a> |
  <a href="#文档">文档</a> |
  <a href="#许可证">许可证</a>
</p>

**Plasma WinPointer** 将 [windows-pointer-linux](https://github.com/junaga/windows-pointer-linux) 的 Windows 11 Q16.16 定点指针引擎以原生 KWin C++ 插件形式带到 **Ubuntu / KDE Plasma 6 Wayland**，配备 **Kirigami QML** 桌面控制面板、轻量命令行工具（`plasma-winpointer-ctl`）与标准 Debian `.deb` 打包。

## 核心特性

- **精确复刻 Windows 11 指针弹道**：完整支持 **1–20 档**指针速度与「提高指针精确度（EPP）」开关，内置冻结的 Q16.16 定点曲线、仅上升跨段单帧平滑、增强/线性独立的带符号亚像素余数累积，以及跨多只物理鼠标共享的会话级状态。
- **游戏 Raw Input 双通道无损保留**：在 KWin 内部将桌面/2D 菜单的加速位移与游戏 3D 视角的未加速原始位移分离传递；内置 `ZeroRawFilter` 防止极慢微调丢包、逐报告 `processFrame` 防止 XWayland 吞帧，兼顾 Wayland `zwp_relative_pointer_v1` 与 XWayland `XI_RawMotion`（Proton / Wine）。
- **Wayland 逻辑空间 HiDPI 对齐**：在 KWin 逻辑像素空间固定按 `96 DPI` 评估曲线，消除 125% / 150% / 200% 及多屏混合缩放下的双重缩放，无需手动填写鼠标 DPI 或回报率即可对齐 Windows 11 视觉位移手感。
- **按设备精细控制**：自动作用于外接物理相对鼠标，支持按稳定 ID 排除指定设备；触摸板、数位板、键盘伴生接口与虚拟设备默认透传。
- **Kirigami 控制面板与轻量 CLI**：提供 Plasma 6 Breeze 风格桌面面板（`plasma-winpointer`），支持草稿/应用/撤销、外部冲突保护、4096 帧内存 trace 与诊断 JSON 导出；同时提供不依赖图形库的轻量 CLI（`plasma-winpointer-ctl`）。
- **标准 `.deb` 托管与 KWin 升级安全门控**：通过 `plasma-winpointer-session.service` 进行 `dpkg` 版本、SHA-256 与 ELF GNU Build ID 多重核验；首次安装即刻热加载生效（免注销），系统升级 KWin 导致不匹配时自动阻止加载并弹出桌面通知。

## 环境要求

| 项目 | 要求 |
| --- | --- |
| 系统平台 | Ubuntu / Kubuntu，x86-64（`amd64`） |
| 桌面会话 | KDE Plasma 6 / Wayland |
| KWin 系列 | 6.7、6.8 系列（`kwin-wayland`、`libkwin6` 与 `kwin-dev` 须为相同版本） |
| 已验证环境 | Ubuntu 26.10（`stonking`）、KWin `4:6.7.5-0ubuntu1`、Qt `6.11.2` |

> [!NOTE]
> 插件直接接入 KWin 内部输入管线并校验 ELF GNU Build ID，绑定特定 KWin 构建。KWin 6.9 及以后在适配前会主动拒绝构建与加载；系统升级 KWin 后，重新编译并覆盖安装 `.deb` 即可。

## 安装

### 1. 安装构建与测试依赖

```bash
sudo apt install -y \
  g++ cmake ninja-build pkg-config dpkg-dev extra-cmake-modules \
  kwin-dev qt6-base-dev qt6-declarative-dev \
  libkf6config-dev libkf6coreaddons-dev libkf6windowsystem-dev \
  libwayland-dev libwayland-bin wayland-protocols libinput-dev \
  libudev-dev libsystemd-dev libxkbcommon-dev libdrm-dev libepoxy-dev \
  libx11-dev libxi-dev libgtest-dev qml6-module-qtquick-dialogs
```

### 2. 一键编译、测试并打包 `.deb`

```bash
./scripts/build-deb.sh
```

脚本将依次配置 CMake、编译全部目标、生成匹配的 `compatibility.json`、运行全部 CTest 并打包生成 `./build/plasma-winpointer_1.0.0_amd64.deb`。

### 3. 安装 `.deb`

```bash
sudo apt install -y ./build/plasma-winpointer_1.0.0_amd64.deb
```

首次安装完成后，`postinst` 会启用并拉起 `plasma-winpointer-session.service`，在校验通过后立即向当前 KWin 热加载插件，**无需注销或重启**。

检查运行状态：

```bash
plasma-winpointer-ctl doctor
plasma-winpointer-ctl status
```

## 使用

### 桌面控制面板（Kirigami QML）

从系统应用菜单启动 **Plasma WinPointer**，或在终端执行：

```bash
plasma-winpointer
```

「设置」「设备」「诊断」三页共用本地草稿，点击底部 **应用** 后统一保存并通知 KWin 生效。关闭窗口后，后台模块与会话检查服务继续运行。

### 命令行（`plasma-winpointer-ctl`）

```bash
# 查看状态与健康体检（doctor 正常返回 0）
plasma-winpointer-ctl status
plasma-winpointer-ctl doctor

# 启停与参数调整
plasma-winpointer-ctl enable
plasma-winpointer-ctl disable --temporary
plasma-winpointer-ctl config set pointer-speed 12/20
plasma-winpointer-ctl config set enhance-pointer-precision off

# 管理设备与查看诊断
plasma-winpointer-ctl devices
plasma-winpointer-ctl devices exclude mouse-<id>
plasma-winpointer-ctl diagnostics --json

# 实时验证游戏 Raw Input 通道
plasma-winpointer-ctl raw-probe wayland
plasma-winpointer-ctl raw-probe x11
```

用户配置保存在 `~/.config/plasma-winpointer/config.json`。

## KWin 升级与卸载

当 `apt` 更新了 `kwin-wayland` / `libkwin6` 时，会话检查服务会自动拦截加载不匹配的旧模块并弹出桌面通知。在源码目录重新打包并覆盖安装即可：

```bash
./scripts/build-deb.sh
sudo apt install -y --reinstall ./build/plasma-winpointer_1.0.0_amd64.deb
```

若升级时当前 KWin 内存中仍驻留旧版模块，请注销并重新登录 Plasma 以切换到新模块。

卸载（自动恢复 KWin 原生输入并安全卸载模块）：

```bash
sudo apt remove plasma-winpointer
# 或连同包元数据一并清除
sudo apt purge plasma-winpointer
```

## 构建与测试

```bash
# 完整编译、运行全部 44 项 CTest（含冻结校验、RELRO 捕获、Kirigami GUI、嵌套 KWin）并打 .deb
./scripts/build-deb.sh

# 仅构建与测试冻结引擎（不依赖 Qt 或 KWin）
cmake -S . -B build-engine -G Ninja -DPW_BUILD_DESKTOP=OFF -DBUILD_TESTING=ON
cmake --build build-engine --parallel 4
ctest --test-dir build-engine --output-on-failure
```

## 文档

- [架构设计](docs/architecture.md)：模块依赖边界、ELF 捕获、Wayland 96 DPI 对齐与双通道原始输入重放。
- [使用指南](docs/usage.md)：Kirigami 控制面板、CLI 命令参考、设备排除、trace 导出与原始输入探针。
- [安装、升级与卸载](docs/installation.md)：`.deb` 生命周期、KWin 升级处理、状态字段表与安装文件清单。
- [算法来源与冻结基线](docs/algorithm-origin.md)：`windows-pointer-linux` 溯源、冻结哈希与 HiDPI 数学说明。
- [构建、测试与验证记录](docs/testing.md)：测试分层、隔离嵌套 KWin 与 Ubuntu 26.10 验证记录。
- [开发规范（AGENTS.md）](AGENTS.md)：冻结约束、依赖隔离、systemd 排序规则与交付要求。

## 许可证

本项目原创代码基于 [MIT License](LICENSE) 发布。

冻结的 Windows 11 指针算法引擎（`src/core/pointer_engine.{hpp,cpp}`）与上游一致性测试源自 [`windows-pointer-linux`](https://github.com/junaga/windows-pointer-linux)，遵循 **BSD 3-Clause License**。完整第三方版权声明与免责条款见 [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) 与 [LICENSES/BSD-3-Clause-windows-pointer-linux.txt](LICENSES/BSD-3-Clause-windows-pointer-linux.txt)。
