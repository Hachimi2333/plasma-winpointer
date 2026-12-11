# 架构与模块设计

[中文首页](../README.zh-CN.md) | [English](../README.md) | **架构设计** | [使用指南](usage.md) | [安装与升级](installation.md) | [算法来源](algorithm-origin.md) | [构建与测试](testing.md)

## 模块分层与依赖边界

生产代码位于 `src/`，自动化测试位于 `tests/`，构建与打包产物仅输出至 `build/`。各内部静态库按职责严格隔离依赖：

| 模块 / 目标 | 职责 | 关键依赖边界 |
| --- | --- | --- |
| `src/core` (`pw_engine`) | 冻结的 Windows 11 Q16.16 定点指针引擎 | 仅依赖 C++23 标准库（零 Qt / KWin 依赖） |
| `src/platform` (`pw_platform`, `pw_runtime_info`) | Ubuntu FHS/XDG 路径、原子 JSON I/O、进程内/文件 ELF GNU Build ID 解析与构建元数据 | `Qt6::Core`, `libdl` |
| `src/config` (`pw_config`) | 配置结构、类型校验、SHA-256 revision 快照、`config.lock` 持锁事务仓储 | `pw_engine`, `pw_platform` |
| `src/input` (`pw_input_validation`, `pw_capture`) | x86-64 ELF `R_X86_64_JUMP_SLOT` 导入表事务 Hook 与逐报告 `libinput` 采集 | `Qt6::Core`, `libinput`, `libdl` |
| `src/kwin` (`plasma_winpointer_kwin`) | 原生 KWin 插件、Session D-Bus 控制接口、输入会话、批次校验、双通道重放与 4096 帧内存诊断 | `KWin::kwin`, `Qt6::DBus`, `libudev` |
| `src/maintenance` (`pw_maintenance`) | Ubuntu `dpkg-query` 版本校验、SHA-256 兼容清单验证、启动策略与 `session_watch` 延迟加载器 | `pw_platform`, `Qt6::DBus`, `KF6::ConfigCore` |
| `src/control` (`pw_control`) | Session D-Bus 传输、状态组合及配置保存/应用事务协调 | `pw_config`, `pw_maintenance` |
| `src/cli` (`plasma-winpointer-ctl`) | 轻量命令行工具与 `systemd --user` 会话监听入口 | **不链接** `Qt6::Gui`/`Widgets`/`Qml`/`Quick`/`libkwin` |
| `src/gui` (`pw_gui`, `plasma-winpointer`) | 无 I/O 草稿模型、异步工作线程、列表模型与 Kirigami QML 桌面面板 | **不链接** `libkwin` |
| `src/probes` (`plasma-winpointer-raw-{wayland,x11}`) | Wayland `zwp_relative_pointer_v1` 与 XWayland XI2 `XI_RawMotion` 实时诊断探针 | `wayland-client` / `libX11`, `libXi` |

## 总体数据流

```mermaid
flowchart LR
    subgraph KWin["kwin_wayland（Wayland 合成器进程）"]
        LI["libinput\n(ELF GOT/PLT Hook 逐报告捕获)"] --> BATCH["InputBatch\n(整批和/时间戳/设备校验)"]
        BATCH -->|"通过"| ENG["PointerEngine\n(冻结 Q16.16, 96 DPI 逻辑空间)"]
        ENG -->|"加速位移 moved"| PM["PointerInputRedirection::processMotion"]
        BATCH -->|"未加速 rawX/rawY"| PM
        PM --> ZRF["ZeroRawFilter\n(加速输出为 0 仍补发 Raw)"]
        PM --> FRM["逐报告 processFrame\n(防止 XWayland 吞帧)"]
    end

    subgraph Session["用户会话"]
        WATCH["plasma-winpointer-session.service\n(plasma-winpointer-ctl internal-watch)"]
        GUI["plasma-winpointer\n(Kirigami QML 面板)"]
        CLI["plasma-winpointer-ctl\n(轻量 CLI)"]
    end

    COMPAT["/usr/share/plasma-winpointer/compatibility.json"]
    CFG["~/.config/plasma-winpointer/config.json"]

    WATCH -->|"dpkg + SHA-256 启动校验"| COMPAT
    WATCH -->|"校验通过 → LoadPlugin"| KWin
    GUI <-->|"Session D-Bus\n/org/kde/KWin/PlasmaWinPointer\ntop.hachimi2333.PlasmaWinPointer1"| KWin
    CLI <-->|"Session D-Bus"| KWin
    GUI <--> CFG
    CLI <--> CFG
    KWin -->|"ApplyConfig 读取"| CFG
```

## 输入会话、双通道重放与 Wayland 逻辑空间

1. **逐报告采集与整批校验**
   - KWin 可能会把同一帧内的多份 `libinput` 相对运动合并为一次 `KWin::InputDevice::pointerMotion` 信号。`src/input/import_hooks.cpp` 通过事务方式改写 `libkwin.so` 进程内导入槽（`libinput_event_pointer_get_dx`、`libinput_event_pointer_get_dy`、`libinput_event_destroy`），在修改前后严格校验并恢复原始内存页保护权限（完整 RELRO 兼容）。
   - `InputBatch` 取出报告队列后，在推进引擎之前校验整批加速/原始位移总和、最后时间戳与设备映射；任何溢出或不匹配都会先停用捕获并恢复原生连接，再将原始合并事件透传一次。
2. **Wayland 逻辑坐标对齐（96 DPI 策略）**
   - Windows 11 的指针弹道运行在**物理像素**坐标空间，在 125%/150%/200% 缩放下通过乘以 `displayDpi / 120` 维持逻辑视觉速度恒定。
   - KWin Wayland 的 `PointerInputRedirection::processMotion` 已经处于**逻辑像素（DIP）**空间（合成器自动按各输出缩放比映射到物理像素）。因此 `src/kwin/motion_replay.cpp` 向冻结的 `PointerEngine` 固定传入 `96 DPI`（同时在诊断记录里保留当前光标所在输出的真实 `display->scale()`），避免 HiDPI 屏幕上的双重缩放，使单屏及多屏混合缩放下的实际视觉移动距离与同缩放 Windows 11 一致。
3. **游戏原始输入（Raw Input）无损保留**
   - `processMotion(moved, {r.rawX, r.rawY}, timestamp, d->pointer)` 将 Windows 11 加速位移与未加速原始 counts 分通道下发。
   - 当慢移导致整数加速输出为 `(0, 0)` 而原始 counts 非零时，`ZeroRawFilter`（位于 `InputFilterOrder::Forward` 之前、锁屏与拖拽过滤器之后）主动向 `wl_seat` 补发 `relativePointerMotion`，防止 FPS 微调丢包。
   - 每重放一份报告即调用一次 `processFrame(d->pointer)`，保证 XWayland 不会在批次内丢弃先前的 `XI_RawMotion`。
4. **会话级状态与设备过滤**
   - 多只外接物理鼠标共享同一个 `PointerEngine` 实例（与 `win32kbase.sys` 一致）。
   - 触摸板、数位板、触摸屏、虚拟设备、被排除设备及非整数 raw 均原样透传且不推进引擎状态。
   - 速度或 EPP 切换不会隐式清空亚像素余数；仅从停用切为启用或显式调用 `ResetState` 时重置引擎状态。

## 配置事务与 Kirigami QML 控制面板

- **配置仓储（`ConfigRepository`）**：读取时计算原字节 SHA-256 作为 `revision`，拒绝符号链接；写入事务先获取 `config.lock`、校验 `expectedRevision` 与字段合法性，再通过 `QSaveFile` 原子替换；写锁一直保持到 `ApplyConfig` 请求完成。
- **损坏保护**：配置文件 JSON 损坏或字段非法时只读报错，绝不用默认值静默覆盖。
- **Kirigami MVC**：`ConfigDraft` 独立维护草稿、已保存值和外部最新值；`GuiController` 将所有文件校验与 D-Bus 调用派发到后台 `GuiWorker` 线程；`src/gui/qml/*.qml` 仅做状态展示与用户意图分发。

## 安全启动门控与 `.deb` 生命周期

- 插件元数据的 `EnabledByDefault` 为 `false`，防止 KWin 升级后无校验直接加载旧 `.so`。
- `plasma-winpointer-session.service` 在每次图形会话启动时执行 `plasma-winpointer-ctl internal-watch`：
  1. 校验系统插件与 `/usr/share/plasma-winpointer/compatibility.json` 的属主、权限与模块 SHA-256；
  2. 检查 `kwinrc` 未绕过启动器开启直接自启；
  3. 通过 `dpkg-query` 验证 `kwin-wayland` 与 `libkwin6` 版本一致且属于受支持的 `6.7 / 6.8` 系列；
  4. 核对 `/usr/lib/x86_64-linux-gnu/libkwin.so.6`（规范路径）与 `/usr/bin/kwin_wayland` 的 SHA-256，以及运行中 KWin 版本；
  5. 全部通过后调用 `org.kde.KWin /Plugins LoadPlugin("plasma_winpointer_kwin")`；插件工厂 `PlasmaWinPointerFactory::create()` 在实例化前再次核对当前进程映射中的 ELF GNU Build ID。
- 若检测到 KWin 内存已驻留旧版 `.so`（升级覆盖场景），仅提示重新登录，不强行热重载；若 KWin 已升级不兼容，阻止加载并发送去重桌面通知。
