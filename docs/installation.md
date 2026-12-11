# 安装、升级与卸载

[中文首页](../README.zh-CN.md) | [English](../README.md) | [架构设计](architecture.md) | [使用指南](usage.md) | **安装与升级** | [算法来源](algorithm-origin.md) | [构建与测试](testing.md)

## 支持环境

| 项目 | 要求 |
| --- | --- |
| 发行版 / 架构 | Ubuntu / Kubuntu，x86-64（`amd64`） |
| 桌面会话 | KDE Plasma 6 / Wayland |
| KWin 系列 | 6.7、6.8 系列（`kwin-wayland`、`libkwin6`、`kwin-dev` 须为相同版本） |
| 已验证环境 | Ubuntu 26.10 (`stonking`)、KWin `4:6.7.5-0ubuntu1`、Qt `6.11.2` |

> [!NOTE]
> 插件直接接入 KWin 内部输入管线并校验 ELF GNU Build ID，因此与特定 KWin 构建强绑定。KWin 6.9 及以上版本会在构建和启动阶段主动拒绝，需完成接口审查后再适配。

---

## 从源码构建并安装 `.deb`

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

### 2. 一键编译、测试并打包

```bash
./scripts/build-deb.sh
```

脚本会依次执行：
1. 以 `RelWithDebInfo` 配置 CMake（验证本机 `kwin-wayland`/`libkwin6`/`kwin-dev` 版本一致并提取 ELF GNU Build ID）；
2. 编译全部目标并生成与 `plasma_winpointer_kwin.so` 精确匹配的 `compatibility.json`；
3. 运行全套 CTest（全部通过才继续打包）；
4. 通过 CPack 生成 `./build/plasma-winpointer_1.0.0_amd64.deb`。

### 3. 安装与即刻生效

```bash
sudo apt install -y ./build/plasma-winpointer_1.0.0_amd64.deb
```

`postinst` 会全局启用 `plasma-winpointer-session.service` 并为当前活跃图形会话立即启动。首次安装时，服务完成 SHA-256 与 `dpkg` 版本核验后会直接向当前运行的 KWin 热加载模块，**无需注销或重启**。

可使用以下命令确认状态：

```bash
systemctl --user status plasma-winpointer-session.service
plasma-winpointer-ctl doctor
```

---

## KWin 更新后的处理

`.deb` 包仅声明 `libkwin6 (>= ...)` 而**不死锁单一小修订号**，因此不会阻塞日常 `sudo apt upgrade`。

当系统通过 `apt` 更新了 `kwin-wayland` / `libkwin6`（包含同版本安全重打包）：
1. 当前已登录会话中驻留的旧 KWin 与旧模块可继续工作，不会中断操作；
2. 下次登录时，`plasma-winpointer-session.service` 会检测到磁盘 KWin 版本或 SHA-256 变化，自动阻止加载旧模块（鼠标安全回退 KDE 原生加速）并弹出桌面通知；
3. 在源码目录重新构建并覆盖安装 `.deb` 即可恢复兼容：

```bash
./scripts/build-deb.sh
sudo apt install -y --reinstall ./build/plasma-winpointer_1.0.0_amd64.deb
```

若覆盖安装时当前 KWin 内存中仍驻留着旧版 `.so`，`doctor` 会报告 `startup_state: "pending-login"` 与 `relogin_required: true`，手动注销并重新登录 Plasma 即可切换到新模块。

### 启动与兼容状态字段说明

| 状态字段 / 取值 | 含义 |
| --- | --- |
| `running_compatible` | 运行中 KWin 与当前已加载模块的 GNU Build ID 是否匹配 |
| `startup_compatible` | 磁盘上 KWin 与已安装模块及 `compatibility.json` 是否匹配 |
| `running_module_matches_install` | 当前驻留内存的模块与磁盘新装 `.so` 是否为同一构建 |
| `startup_state: ready` | 全部安全门控通过，允许加载模块 |
| `startup_state: pending-login` | 运行中 KWin 或已驻留模块落后于磁盘版本，需重新登录 |
| `startup_state: repair-required` | 磁盘 KWin 构建已更新，需重新运行 `./scripts/build-deb.sh` 并重装 `.deb` |
| `startup_state: unsupported` | 磁盘 KWin 超出受支持的 6.7/6.8 系列，需先做代码适配 |
| `startup_state: blocked` | 模块校验失败、权限异常、兼容清单损坏或 `kwinrc` 误启直接自启 |
| `startup_state: pending-kwin` | 尚未检测到 `org.kde.KWin` 会话服务 |

---

## 卸载

```bash
sudo apt remove plasma-winpointer
# 或连同包元数据一并清理
sudo apt purge plasma-winpointer
```

`prerm` 会在删除文件前自动停止并禁用 `plasma-winpointer-session.service`，并调用 `plasma-winpointer-ctl internal-shutdown` 恢复 KWin 原生信号连接、还原 ELF 导入表并卸载模块，立即恢复 KDE 原生指针行为。用户个人配置文件 `~/.config/plasma-winpointer/config.json` 保留在用户目录中，可按需手动删除。

---

## `.deb` 安装文件清单

| 路径 | 用途 |
| --- | --- |
| `/usr/bin/plasma-winpointer` | Kirigami QML 桌面控制面板 |
| `/usr/bin/plasma-winpointer-ctl` | 轻量命令行工具与会话监听入口 |
| `/usr/lib/x86_64-linux-gnu/qt6/plugins/kwin/plugins/plasma_winpointer_kwin.so` | 原生 KWin C++ 输入插件 |
| `/usr/lib/x86_64-linux-gnu/plasma-winpointer/plasma-winpointer-raw-{wayland,x11}` | Wayland / XWayland Raw Input 诊断探针 |
| `/usr/share/plasma-winpointer/compatibility.json` | 编译期生成的 KWin 与模块 SHA-256 / GNU Build ID 兼容基线 |
| `/usr/lib/systemd/user/plasma-winpointer-session.service` | 用户级安全启动检查与加载服务（`WantedBy=plasma-workspace.target`） |
| `/usr/share/applications/top.hachimi2333.plasmawinpointer.desktop` | KDE 应用菜单桌面入口 |
| `/usr/share/icons/hicolor/scalable/apps/plasma-winpointer.svg` | 应用矢量图标 |
| `/usr/share/doc/plasma-winpointer/` | MIT 与 BSD-3-Clause 版权声明文件 |
| `~/.config/plasma-winpointer/config.json` | 用户个人配置（运行时按需创建） |
| `~/.local/state/plasma-winpointer/notification.json` | 桌面异常通知去重记录（运行时按需创建） |
