# 构建、测试与验证记录

[中文首页](../README.zh-CN.md) | [English](../README.md) | [架构设计](architecture.md) | [使用指南](usage.md) | [安装与升级](installation.md) | [算法来源](algorithm-origin.md) | **构建与测试**

## 构建模式

测试仅使用 GTest、Qt Test、Python 标准库 `unittest` 与 CTest，不依赖 pytest 或第三方 Python 包。

### 1. 完整构建、测试并打包 `.deb`（推荐）

```bash
./scripts/build-deb.sh
```

### 2. 手动 CMake 构建与按标签运行测试

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_INSTALL_PREFIX=/usr \
  -DBUILD_TESTING=ON
cmake --build build --parallel 4

# 运行全部测试
ctest --test-dir build --output-on-failure

# 按标签运行
ctest --test-dir build -L unit --output-on-failure
ctest --test-dir build -L contract --output-on-failure
ctest --test-dir build -L integration --output-on-failure

# 单独运行嵌套 KWin 测试或 Kirigami 离屏测试
ctest --test-dir build -R '^nested_kwin$' --output-on-failure
ctest --test-dir build -R '^gui_kirigami$' --output-on-failure
```

### 3. 纯引擎构建（无需 Qt / KWin / Python）

```bash
cmake -S . -B build-engine -G Ninja -DPW_BUILD_DESKTOP=OFF -DBUILD_TESTING=ON
cmake --build build-engine --parallel 4
ctest --test-dir build-engine --output-on-failure
```

---

## 测试目录与覆盖职责

| 目录 / 测试 | 标签 | 覆盖内容 |
| --- | --- | --- |
| `frozen_engine` (`cmake/VerifyFrozen.cmake`) | `contract;unit` | 校验 `pointer_engine.{hpp,cpp}` 与 `state_baseline.hpp` 原字节 SHA-256 |
| `tests/engine` (`pw_engine_test`, 19 项) | `unit` | 1–20 档 × EPP 开/关 × 5 DPI 独立参考模型穷举、场景追踪、160 步冻结状态基线、极限防溢出 |
| `tests/unit` (`pw_core_test`, `pw_config_test`, `pw_draft_test`, `pw_startup_test`) | `unit` | ELF Build ID 解析、坐标/批次校验、配置锁/冲突/损坏只读保护、`ConfigDraft` 状态机、Ubuntu `dpkg` 启动策略与升级重登判定 |
| `tests/unit/artifact_test.py` (`artifact_boundaries`) | `contract` | 检查 CLI 不链接 Qt Gui/QML/Widgets、GUI 不链接 `libkwin`、正式 `.so` 不含测试符号、`compatibility.json` 校验一致，以及 `plasma-winpointer-session.service` 不含 `After=graphical-session.target` 排序环 |
| `tests/integration/capture_test.cpp` (`pw_capture_test`, 6 项) | `integration` | 真实完整 RELRO 共享库 `R_X86_64_JUMP_SLOT` 导入表安装/还原、页权限恢复、去重、跨线程与溢出隔离 |
| `tests/integration/gui_test.cpp` (`gui_kirigami`) | `integration` | 离屏平台加载 `qrc:/qml/Main.qml`（零自身 QML 报错）、验证核心控件、`GuiController` 草稿/撤销/离线保存与诊断 JSON 导出 |
| `tests/system/nested_test.py` (`nested_kwin`) | `integration` | 私有 D-Bus 下启动隔离 `kwin_wayland --virtual --xwayland --scale 1.25`，验证正式插件加载、RELRO 捕获、`scale=1.25 / dpi=96` 逻辑对齐、多鼠标共享状态、触摸板透传、热插拔、4096 条 trace、设备排除、损坏批次回退、Wayland `zwp_relative_pointer_v1` & XWayland `XI_RawMotion` 逐报告原始位移一致、零输出保留 Raw，以及错误 Build ID 工厂拒载 |

## 隔离保证

- 集成测试通过 `tests/support/harness.py` 与 `qt_runner.py` 注入临时 `HOME` / `XDG_*`、私有 `dbus-run-session`（禁用桌面服务自动激活）和独立 Wayland socket，并以进程组统一清理子进程。
- 测试日志保存在 `build/test-artifacts/<suite>/<run-id>/`。自动化测试不会向真实系统部署插件或影响当前运行中的 KWin。

## 验证记录（2026-12-11）

- **环境**：Ubuntu 26.10 (`stonking`, x86_64) / KDE Plasma Wayland / `kwin-wayland` & `libkwin6` & `kwin-dev` `4:6.7.5-0ubuntu1` / Qt `6.11.2` / GCC `15.3.0` / libinput `1.31.3`。
- **自动化结果**：`44/44` CTest 全部通过（0 失败、0 跳过，耗时约 3.35s）；`systemd-analyze --user verify /usr/lib/systemd/user/plasma-winpointer-session.service` 零警告通过。
- **本机安装验收**：安装 `plasma-winpointer_1.0.0_amd64.deb` 后，`plasma-winpointer-session.service` 正常运行，`plasma-winpointer-ctl doctor` 返回 `0`（`loaded: true`, `active: true`, `healthy: true`, `running_module_matches_install: true`, `dpi_policy: "wayland-logical-96"`），在 `1.25×` 缩放屏幕上实时接管外接鼠标并透传触摸板。
> [!NOTE]
> **未覆盖边界**：真实多屏混合缩放跨屏、休眠唤醒恢复以及真实游戏内端到端延迟仍需在目标硬件上由人工进一步实测，自动化嵌套 KWin 测试不替代上述硬件验证。
