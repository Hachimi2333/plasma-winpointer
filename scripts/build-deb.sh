#!/usr/bin/env bash
set -euo pipefail
umask 022

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"

echo "==> Configuring CMake (RelWithDebInfo, prefix=/usr)..."
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DBUILD_TESTING=ON

echo "==> Building all targets..."
cmake --build "${BUILD_DIR}" --parallel "${BUILD_JOBS:-4}"

echo "==> Running automated test suite (CTest)..."
ctest --test-dir "${BUILD_DIR}" --output-on-failure

echo "==> Packaging Debian .deb..."
(cd "${BUILD_DIR}" && cpack -G DEB)

DEB_FILE="$(ls -1t "${BUILD_DIR}"/plasma-winpointer_*.deb | head -n 1)"
echo ""
echo "==> Package built successfully: ${DEB_FILE}"
echo "==> Package metadata:"
dpkg-deb -I "${DEB_FILE}"
echo "==> Package contents:"
dpkg-deb -c "${DEB_FILE}"
echo ""
echo "Install with:   sudo apt install ./build/$(basename "${DEB_FILE}")"
echo "Uninstall with: sudo apt remove plasma-winpointer"
echo "Purge with:     sudo apt purge plasma-winpointer"
