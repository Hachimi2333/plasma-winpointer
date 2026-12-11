# Plasma WinPointer Development Guidelines (`AGENTS.md`)

## 1. Frozen Core & Input Invariants

- **Frozen Engine Files**: `src/core/pointer_engine.cpp`, `src/core/pointer_engine.hpp`, and `tests/engine/state_baseline.hpp` are frozen and verified on every test run by `cmake/VerifyFrozen.cmake`.
  - Current SHA-256 digests:
    - `src/core/pointer_engine.cpp`: `3de037052acd11b621609f73690e0e72dc226a2e45b8ba0b5366a1ec6d7fc46d`
    - `src/core/pointer_engine.hpp`: `164f4fb90262ed8050bc69ce29e30aafb249974ab282bf71b3f345f54f113217`
    - `tests/engine/state_baseline.hpp`: `f3bec13c3469847100d94197ed365fd9a8a932ba8066a9433aa65625c28a6b8f`
  - Never modify Windows 11 Q16.16 curve constants, fixed-point rounding, remainder semantics, segment history, or reset rules — and never reformat these files or regenerate baseline expectations to silence test failures.
- **Wayland Logical Space & Dual-Channel Replay**:
  - `src/kwin/motion_replay.cpp` evaluates `PointerEngine::apply(*integer, 96)` in Wayland logical pixel space (recording each report's live `display->scale()` and `dpi = 96` in diagnostics) so HiDPI outputs (125% / 150% / 200%) match Windows 11 visual travel without double-scaling.
  - Accelerated desktop motion (`moved`) and untouched hardware raw counts (`{r.rawX, r.rawY}`) must stay cleanly separated across `KWin::PointerInputRedirection::processMotion`.
  - Preserve `ZeroRawFilter` (forward nonzero raw motion when integer accelerated output is zero) and per-report `processFrame(d->pointer)` (required so XWayland does not collapse batched relative motion).
- **Batch Validation & Fail-Safe Fallback**:
  - Full batch sum, timestamp, and device-mapping validation must complete **before** advancing `PointerEngine`. On mismatch or queue overflow, deactivate capture, restore native KWin signal connections, and forward the original coalesced event once.
  - Never add disk I/O, synchronous D-Bus calls, or per-report heap allocations to the input hot path. Never compile the input path with `-ffast-math` or report-merging shortcuts.

## 2. Architecture & Dependency Boundaries

- **Target Isolation** (enforced by `tests/unit/artifact_test.py`):
  - `pw_engine`: pure C++23 standard library only (must build cleanly with `-DPW_BUILD_DESKTOP=OFF`).
  - `plasma-winpointer-ctl` (CLI): links `Qt6::Core`, `Qt6::DBus`, `KF6::ConfigCore` only — **must never link** `Qt6::Gui`, `Qt6::Widgets`, `Qt6::Qml`, `Qt6::Quick`, or `libkwin`.
  - `plasma-winpointer` (Kirigami QML GUI): **must never link** `libkwin`.
  - Production `plasma_winpointer_kwin.so`: **must never export or embed** `PW_TESTING` hooks (`TestReports`, `TestHotplug`, `TestEnvironment`, `appendForTest`).
- **Kirigami QML MVC Discipline**:
  - QML views (`src/gui/qml/*.qml`) only bind to `GuiController` / `DeviceModel` and emit user intents. They must never perform file I/O, subprocess calls, or D-Bus requests directly.
  - `GuiWorker` and its private Session D-Bus connection live exclusively on `GuiController`'s dedicated worker thread.
  - Because `src/gui/qml.qrc` is compiled into static library `pw_gui`, keep `Q_INIT_RESOURCE(qml)` invoked from `GuiController` so every binary linking `pw_gui` (both `plasma-winpointer` and `pw_gui_test`) registers QML resources reliably.
  - Keep `ConfigDraft` free of `QObject`, I/O, and transport dependencies. Background refreshes must never clobber unsaved local edits; corrupt configuration files must remain read-only and never be silently overwritten with defaults.
- **Configuration & Protocol Stability**:
  - All config mutations go through `ConfigRepository::Transaction` holding `config.lock`, validating SHA-256 `revision` before atomic `QSaveFile` replacement, and keeping the lock alive through `ApplyConfig`.
  - Keep stable Session D-Bus naming (`/org/kde/KWin/PlasmaWinPointer`, interface `top.hachimi2333.PlasmaWinPointer1`), KWin plugin ID (`plasma_winpointer_kwin`), and config path (`~/.config/plasma-winpointer/config.json`).

## 3. Ubuntu / Debian `.deb` & `systemd --user` Rules

- **Target Environment**: Ubuntu / Kubuntu x86-64, KDE Plasma 6 Wayland, KWin 6.7 / 6.8 series (`KWin >= 6.9` is intentionally rejected at configure time until audited).
- **CMake & CPack**:
  - Locate `libkwin` across `IMPORTED_LOCATION_NONE`, `IMPORTED_LOCATION_RELEASE`, `IMPORTED_LOCATION_RELWITHDEBINFO`, and `IMPORTED_LOCATION` (Debian/Ubuntu KWin CMake exports use `IMPORTED_LOCATION_NONE`).
  - Keep `CPACK_STRIP_FILES OFF` so the installed `/usr/lib/x86_64-linux-gnu/qt6/plugins/kwin/plugins/plasma_winpointer_kwin.so` matches the SHA-256 and GNU Build ID recorded in `/usr/share/plasma-winpointer/compatibility.json` bit-for-bit.
  - Do not pin `Depends: libkwin6 (= ...)` to an exact revision in `.deb` control metadata; let `apt upgrade` proceed cleanly while `plasma-winpointer-session.service` and `PlasmaWinPointerFactory::create()` safely gate loading via `dpkg-query` + SHA-256 + ELF GNU Build ID.
- **Systemd User Unit Ordering (Critical)**:
  - `packaging/systemd/plasma-winpointer-session.service.in` uses `WantedBy=plasma-workspace.target` and `PartOf=graphical-session.target`.
  - In KDE Plasma 6, `plasma-workspace.target` declares `Before=graphical-session.target`. **Never add `graphical-session.target` to `After=`** in `plasma-winpointer-session.service.in`, as doing so creates a systemd ordering cycle that deletes the startup job on boot/login. Keep `After=plasma-kwin_wayland.service` only (verified by `tests/unit/artifact_test.py` and `systemd-analyze --user verify`).

## 4. Testing, Verification & Delivery

- **Test Stack**: Use GTest, Qt Test, Python standard library `unittest`, and CTest only (no third-party Python test frameworks).
- **Strict Isolation**: All automated tests run against temporary `HOME`/`XDG_*` directories, a private `dbus-run-session`, isolated Wayland sockets, and offscreen Qt (`QT_QPA_PLATFORM=offscreen`). Automated tests must never modify the host desktop session, real `~/.config`, or `/usr`.
- **Standard Build & Verification Commands**:
  ```bash
  # Pure engine build & tests (no Qt/KWin required)
  cmake -S . -B build-engine -G Ninja -DPW_BUILD_DESKTOP=OFF -DBUILD_TESTING=ON
  cmake --build build-engine --parallel 4
  ctest --test-dir build-engine --output-on-failure

  # Full build, all 44 CTests, and .deb packaging
  ./scripts/build-deb.sh

  # Verify systemd user unit ordering after changes
  systemd-analyze --user verify /usr/lib/systemd/user/plasma-winpointer-session.service
  ```
- **Delivery Discipline**:
  - Run `./scripts/build-deb.sh` and confirm 100% of CTests pass (including `frozen_engine`, `gui_kirigami`, `nested_kwin`, and `artifact_boundaries`) before committing or releasing.
  - Report verified automated tests separately from live-hardware checks; nested virtual KWin tests do not substitute for real mouse, sleep/resume, or real game verification.
