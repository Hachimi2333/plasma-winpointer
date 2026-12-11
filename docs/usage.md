# 使用指南

[中文首页](../README.zh-CN.md) | [English](../README.md) | [架构设计](architecture.md) | **使用指南** | [安装与升级](installation.md) | [算法来源](algorithm-origin.md) | [构建与测试](testing.md)

## Kirigami 桌面控制面板

安装 `.deb` 后，可直接从 KDE 应用菜单打开 **Plasma WinPointer**，或在终端运行：

```bash
plasma-winpointer
```

面板采用 Qt6 QML + Kirigami（`org.kde.desktop` Breeze 桌面风格），自动跟随系统明暗主题与缩放：

- **设置页**：配置总开关、1–20 档 Windows 11 指针速度滑块/数值框、「提高指针精确度（EPP）」开关，并实时查看模块加载、实际生效、CLI 临时覆盖、健康状态与下次启动状态。
- **设备页**：列出 KWin 识别到的指针设备（含设备名称、当前状态与稳定设备 ID）。可逐个勾选排除物理鼠标使其回退系统原生处理；触摸板、键盘伴生接口与虚拟设备默认透传；已排除但当前断开的鼠标也保留在列表中以便随时取消排除。
- **诊断页**：展示运行/启动兼容性、已安装 KWin 版本、累计处理/透传/批次数、最近样本的原始位移、处理后位移、当前屏幕缩放与有效 DPI（`96 DPI`）。支持开启/关闭 4096 帧内存逐报告 trace、导出诊断 JSON 快照、重置算法状态以及一键复制终端维护命令。

### 草稿、冲突保护与生命周期

- 总开关、速度、EPP、设备排除和 trace 共享同一份本地草稿，切页不丢失；点击底部 **应用** 后一次性写入 `~/.config/plasma-winpointer/config.json` 并通知 KWin 模块生效（同时清除 CLI 的临时启停覆盖）。
- 关闭窗口时若仍有未保存草稿，会弹出确认框提供「应用并关闭」「放弃修改」「取消」。
- 若外部（例如 CLI）修改了配置文件，面板会保留当前未应用草稿并弹出冲突提示，点击「撤销修改」即可重新加载最新配置。
- 若配置文件损坏，面板进入只读诊断状态并展示错误与文件路径，不会用默认值覆盖原文件。
- 关闭面板窗口不会停止指针加速或会话监听服务；窗口最小化或隐藏时自动暂停 2 秒状态轮询。

---

## 命令行工具（`plasma-winpointer-ctl`）

`plasma-winpointer-ctl` 不依赖 Qt Gui / QML，可在终端、SSH 或脚本中独立使用：

```bash
# 打开桌面控制面板
plasma-winpointer-ctl gui

# 查看状态与健康体检（doctor 正常返回 0，异常/待重登/需重编返回 1，参数错返回 2）
plasma-winpointer-ctl status
plasma-winpointer-ctl status --json
plasma-winpointer-ctl doctor
plasma-winpointer-ctl info --json

# 持久启停（写入 ~/.config/plasma-winpointer/config.json）
plasma-winpointer-ctl enable
plasma-winpointer-ctl disable

# 临时启停（仅影响当前会话，不改配置文件）
plasma-winpointer-ctl disable --temporary
plasma-winpointer-ctl enable --temporary

# 读取与修改配置
plasma-winpointer-ctl config get
plasma-winpointer-ctl config set pointer-speed 10/20
plasma-winpointer-ctl config set enhance-pointer-precision on
plasma-winpointer-ctl config set trace on
plasma-winpointer-ctl config set trace off

# 设备查询与按 ID 排除/恢复
plasma-winpointer-ctl devices
plasma-winpointer-ctl devices exclude mouse-0123456789abcdef01234567
plasma-winpointer-ctl devices include mouse-0123456789abcdef01234567

# 诊断与状态重置
plasma-winpointer-ctl diagnostics --json
plasma-winpointer-ctl reset-state
```

### 说明

- **设备 ID**：形如 `mouse-<24位十六进制>`，由厂商/型号/名称与 udev `ID_SERIAL`（或 `ID_PATH`）哈希生成，不依赖重启会漂移的 `eventN` 节点号。
- **状态含义**：`idle` 表示模块已启用且正常运行，只是尚未收到物理鼠标位移报告，属于健康状态（`doctor` 返回 0）。
- **trace 记录**：默认关闭，仅保存在 KWin 模块内存环形缓冲区中（最多 4096 份），关闭后清空；关闭 GUI 不会自动关闭 trace。

---

## 游戏原始输入（Raw Input）实时探针

内置 Wayland 与 XWayland 两个独立探针，用于实测游戏通道收到的原始未加速位移：

```bash
# Wayland 原生 zwp_relative_pointer_v1 探针
plasma-winpointer-ctl raw-probe wayland

# XWayland XInput2 XI_RawMotion 探针（Proton / Wine / X11 游戏路径）
plasma-winpointer-ctl raw-probe x11
```

探针窗口会向标准输出逐报告打印 JSON（包含 `raw_x`、`raw_y` 等字段），关闭窗口或按 `Ctrl+C` 结束。
