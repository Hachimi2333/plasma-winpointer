<p align="center">
  <img src="packaging/icons/plasma-winpointer.svg" width="112" height="112" alt="Plasma WinPointer">
</p>

<h1 align="center">Plasma WinPointer</h1>

<p align="center">Windows 11 pointer ballistics for KDE Plasma 6 Wayland — with untouched raw input for games.</p>

<p align="center"><strong>English</strong> | <a href="README.zh-CN.md">简体中文</a></p>

<p align="center">
  <a href="#features">Features</a> |
  <a href="#installation">Installation</a> |
  <a href="#usage">Usage</a> |
  <a href="#building-and-testing">Build &amp; Test</a> |
  <a href="#documentation">Documentation</a> |
  <a href="#license">License</a>
</p>

**Plasma WinPointer** brings the audited Windows 11 Q16.16 fixed-point pointer engine from [windows-pointer-linux](https://github.com/junaga/windows-pointer-linux) to **Ubuntu / KDE Plasma 6 Wayland** as a native KWin C++ plugin, paired with a **Kirigami QML** desktop control panel, a lightweight CLI (`plasma-winpointer-ctl`), and standard Debian `.deb` packaging.

## Features

- **Exact Windows 11 pointer ballistics** — full **1–20** pointer speed levels and **Enhance Pointer Precision (EPP)** toggle, using the frozen Q16.16 fixed-point curve, upward-only segment transition smoothing, independent signed subpixel remainders, and session-wide shared state across physical mice.
- **Preserved raw input for games** — dual-channel replay inside KWin keeps unaccelerated hardware counts untouched for Wayland `zwp_relative_pointer_v1` and XWayland `XI_RawMotion` (including `ZeroRawFilter` to prevent lost slow micro-movements and per-report `processFrame` for XWayland), while desktop and in-game 2D menu cursors keep Windows 11 acceleration.
- **Wayland logical HiDPI alignment** — evaluates the engine at `96 DPI` in KWin's logical pixel coordinate space to avoid double-scaling on 125% / 150% / 200% and mixed-DPI multi-monitor setups, matching Windows 11 visual travel distance without entering mouse DPI or polling rate.
- **Per-device control** — accelerates physical relative mice and lets you exclude individual devices by stable ID; touchpads, tablets, keyboards, and virtual devices pass through untouched.
- **Kirigami GUI & lightweight CLI** — Plasma 6 Breeze desktop panel (`plasma-winpointer`) with draft/apply/revert workflow, conflict protection, and 4096-report diagnostic trace export, plus a zero-GUI CLI (`plasma-winpointer-ctl`).
- **Safe `.deb` packaging & KWin upgrade guard** — built-in `dpkg`, SHA-256, and ELF GNU Build ID verification via `plasma-winpointer-session.service`; hot-loads immediately on fresh install (no logout required) and blocks mismatched loads cleanly after KWin updates.

## Requirements

| Component | Requirement |
| --- | --- |
| Platform | Ubuntu / Kubuntu, x86-64 (`amd64`) |
| Session | KDE Plasma 6 / Wayland |
| KWin | 6.7 and 6.8 series (`kwin-wayland`, `libkwin6`, and `kwin-dev` must match) |
| Verified environment | Ubuntu 26.10 (`stonking`), KWin `4:6.7.5-0ubuntu1`, Qt `6.11.2` |

> [!NOTE]
> Because the module uses KWin internal interfaces and verifies ELF GNU Build IDs, it is bound to a specific KWin build. KWin 6.9 and newer are intentionally rejected until audited. After a KWin package update, rebuild and reinstall the `.deb` package.

## Installation

### 1. Install build and test dependencies

```bash
sudo apt install -y \
  g++ cmake ninja-build pkg-config dpkg-dev extra-cmake-modules \
  kwin-dev qt6-base-dev qt6-declarative-dev \
  libkf6config-dev libkf6coreaddons-dev libkf6windowsystem-dev \
  libwayland-dev libwayland-bin wayland-protocols libinput-dev \
  libudev-dev libsystemd-dev libxkbcommon-dev libdrm-dev libepoxy-dev \
  libx11-dev libxi-dev libgtest-dev qml6-module-qtquick-dialogs
```

### 2. Build, test, and package `.deb`

```bash
./scripts/build-deb.sh
```

The script configures CMake, builds all targets, generates a matching `compatibility.json`, runs the full CTest suite, and produces `./build/plasma-winpointer_1.0.0_amd64.deb`.

### 3. Install `.deb`

```bash
sudo apt install -y ./build/plasma-winpointer_1.0.0_amd64.deb
```

On a fresh install, `postinst` enables and starts `plasma-winpointer-session.service`, which verifies KWin compatibility and hot-loads the plugin immediately without logging out.

Verify installation health:

```bash
plasma-winpointer-ctl doctor
plasma-winpointer-ctl status
```

## Usage

### Control panel (Kirigami QML)

Open **Plasma WinPointer** from your application launcher, or run:

```bash
plasma-winpointer
```

Edits across **Settings**, **Devices**, and **Diagnostics** stay in a local draft until you click **应用 (Apply)**. Closing the window leaves the KWin module and session guard running in the background.

### Command line (`plasma-winpointer-ctl`)

```bash
# Status and installation health check (doctor exits 0 when healthy)
plasma-winpointer-ctl status
plasma-winpointer-ctl doctor

# Enable, disable, and configure settings
plasma-winpointer-ctl enable
plasma-winpointer-ctl disable --temporary
plasma-winpointer-ctl config set pointer-speed 12/20
plasma-winpointer-ctl config set enhance-pointer-precision off

# Inspect devices, exclude a mouse, and check diagnostics
plasma-winpointer-ctl devices
plasma-winpointer-ctl devices exclude mouse-<id>
plasma-winpointer-ctl diagnostics --json

# Live raw input diagnostic probes
plasma-winpointer-ctl raw-probe wayland
plasma-winpointer-ctl raw-probe x11
```

User settings are stored in `~/.config/plasma-winpointer/config.json`.

## KWin Updates & Uninstallation

When `apt` updates `kwin-wayland` / `libkwin6`, the session loader automatically blocks loading the mismatched module and displays a desktop notification. Rebuild and reinstall from the source directory:

```bash
./scripts/build-deb.sh
sudo apt install -y --reinstall ./build/plasma-winpointer_1.0.0_amd64.deb
```

If an older `.so` was already resident in the running KWin process during an upgrade, log out and log back in to switch to the newly installed module.

To uninstall (automatically restores native KWin pointer input and unloads the module):

```bash
sudo apt remove plasma-winpointer
# or remove package metadata as well
sudo apt purge plasma-winpointer
```

## Building and Testing

```bash
# Full build, 44 CTests (engine, unit, RELRO capture, Kirigami GUI, nested KWin), and .deb
./scripts/build-deb.sh

# Engine-only build and tests (no Qt or KWin required)
cmake -S . -B build-engine -G Ninja -DPW_BUILD_DESKTOP=OFF -DBUILD_TESTING=ON
cmake --build build-engine --parallel 4
ctest --test-dir build-engine --output-on-failure
```

## Documentation

Detailed guides (in Chinese) and contributor rules:

- [Architecture](docs/architecture.md) — module boundaries, ELF capture, Wayland 96-DPI alignment, and dual-channel raw input replay.
- [User Guide](docs/usage.md) — Kirigami GUI workflow, CLI reference, device exclusion, trace export, and raw probes.
- [Installation & Troubleshooting](docs/installation.md) — `.deb` lifecycle, KWin upgrades, status fields, and installed file manifest.
- [Algorithm Origin](docs/algorithm-origin.md) — upstream `windows-pointer-linux` provenance, frozen hashes, and HiDPI math.
- [Testing & Validation](docs/testing.md) — test layers, nested KWin isolation, and Ubuntu 26.10 verification records.
- [Development Guidelines](AGENTS.md) — frozen invariants, dependency boundaries, systemd rules, and delivery workflow.

## License

Original project code is licensed under the [MIT License](LICENSE).

The frozen Windows 11 pointer engine (`src/core/pointer_engine.{hpp,cpp}`) and upstream conformance tests are derived from [`windows-pointer-linux`](https://github.com/junaga/windows-pointer-linux) and licensed under the **BSD 3-Clause License**. See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) and [LICENSES/BSD-3-Clause-windows-pointer-linux.txt](LICENSES/BSD-3-Clause-windows-pointer-linux.txt) for full copyright notices and disclaimers.
