# 算法来源、冻结基线与 Wayland 缩放说明

[中文首页](../README.zh-CN.md) | [English](../README.md) | [架构设计](architecture.md) | [使用指南](usage.md) | [安装与升级](installation.md) | **算法来源** | [构建与测试](testing.md)

## 上游算法来源

Plasma WinPointer 的核心 Windows 11 Q16.16 定点指针弹道引擎及独立参考模型测试改编自 [`windows-pointer-linux`](https://github.com/junaga/windows-pointer-linux)：

- **上游版本**：`1.0.0`
- **来源提交**：[`0bdd644d420737a7aea506e252fc5e12db34c599`](https://github.com/junaga/windows-pointer-linux/tree/0bdd644d420737a7aea506e252fc5e12db34c599)
- **许可证**：**BSD 3-Clause License**（完整条款保留在 [LICENSES/BSD-3-Clause-windows-pointer-linux.txt](../LICENSES/BSD-3-Clause-windows-pointer-linux.txt) 与 [THIRD_PARTY_LICENSES.md](../THIRD_PARTY_LICENSES.md)，并随 `.deb` 安装至 `/usr/share/doc/plasma-winpointer/copyright`）

本地保留并归属 `winpointer` 命名空间的衍生文件：
- 生产核心引擎：`src/core/pointer_engine.hpp`、`src/core/pointer_engine.cpp`
- 独立直线参考模型与一致性测试：`tests/engine/reference_model.hpp`、`tests/engine/engine_test.cpp`、`tests/engine/model_test.cpp`、`tests/engine/scenario_test.cpp`

相较上游提交，核心算法仅调整命名空间、头文件路径与来源注释；5 点曲线常量、Q16.16 斜率/截距构造、$\max(|x|,|y|) + \min(|x|,|y|)/2$ 距离近似、仅上升跨段单帧平滑（`m_previousSegment < segment`）、1–20 档线性增益表、增强/线性相互独立的带符号亚像素余数、负数 `multiplyQ16` 修正及零报告历史保留规则全部保持原样。

## 冻结校验

> [!IMPORTANT]
> [cmake/VerifyFrozen.cmake](../cmake/VerifyFrozen.cmake) 会在每次 CTest 运行 `frozen_engine` 时校验以下三个文件的 SHA-256 原字节，防止后续改动或代码格式化误触核心数值逻辑与历史基线。禁止通过重生成期望哈希来掩盖失败。

| 文件 | 冻结 SHA-256 |
| --- | --- |
| `src/core/pointer_engine.cpp` | `3de037052acd11b621609f73690e0e72dc226a2e45b8ba0b5366a1ec6d7fc46d` |
| `src/core/pointer_engine.hpp` | `164f4fb90262ed8050bc69ce29e30aafb249974ab282bf71b3f345f54f113217` |
| `tests/engine/state_baseline.hpp` | `f3bec13c3469847100d94197ed365fd9a8a932ba8066a9433aa65625c28a6b8f` |

`tests/engine/state_baseline.hpp` 保存了 160 步跨配置、跨 EPP、跨 DPI 与显式重置的冻结连续状态结果，测试只读取比对，不提供重生成入口。

## Wayland 逻辑空间 96 DPI 对齐说明

虽然 `PointerEngine` 保留了完整的 `displayDpi` 曲线构造参数（并在单元测试中继续对 `96 / 120 / 144 / 192 / 480 DPI` 全覆盖校验），但本项目的 KWin 重放层（[src/kwin/motion_replay.cpp](../src/kwin/motion_replay.cpp)）在 Wayland 下**固定传入 `96 DPI`**，原因如下：

- 在 **Windows 11** 中，鼠标指针位移运行在**物理像素**坐标空间。当显示器设为 150% 缩放（144 DPI）时，`win32kbase.sys` 将曲线 Y 值乘以 $144 / 120 = 1.5 \times (96 / 120)$，使光标多移动 1.5× 物理像素，正好抵消 UI 放大 1.5×，从而保持跨 UI 元素与物理屏幕尺度的一致手感。
- 在 **KDE Plasma Wayland（KWin）** 中，`PointerInputRedirection::processMotion` 接收的 `delta` 已经是**逻辑像素（DIP）**——1 个逻辑像素在 150% 缩放屏幕上已经对应 1.5 个物理像素。
- 因此，如果再把 `144 DPI` 传给引擎并把结果直接送入 KWin 逻辑空间，光标会在 150% 屏幕上叠加两次 1.5× 缩放（实际物理位移变成 2.25×）。固定传入 `96 DPI` 后：
  - 100% 屏幕：输出 $N$ 逻辑像素 = $N$ 物理像素（对齐 Windows 100% / 96 DPI）；
  - 125% 屏幕：输出 $N$ 逻辑像素 = $1.25N$ 物理像素（对齐 Windows 125% / 120 DPI）；
  - 150% 屏幕：输出 $N$ 逻辑像素 = $1.5N$ 物理像素（对齐 Windows 150% / 144 DPI）；
  - 200% 屏幕：输出 $N$ 逻辑像素 = $2N$ 物理像素（对齐 Windows 200% / 192 DPI）。

在单屏及多屏混合缩放场景下，无需手动填写显示器缩放即可自动与同缩放 Windows 11 的视觉指针速度保持一致。
