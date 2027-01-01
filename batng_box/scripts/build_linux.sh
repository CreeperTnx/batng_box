#!/usr/bin/env bash
# Linux 构建脚本：生成可执行文件 + .deb + .tar.gz
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build"
DIST_DIR="${ROOT}/dist"

echo "==> 构建目录: ${BUILD_DIR}"
cmake -S "${ROOT}" -B "${BUILD_DIR}" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" --parallel

echo "==> 自检"
QT_QPA_PLATFORM=offscreen "${BUILD_DIR}/batng_box" --selftest

echo "==> 生成安装包 (DEB / TGZ)"
mkdir -p "${DIST_DIR}"
(cd "${BUILD_DIR}" && cpack)
mv "${BUILD_DIR}"/*.deb "${BUILD_DIR}"/*.tar.gz "${DIST_DIR}/" 2>/dev/null || true

echo "==> 产物"
ls -lh "${DIST_DIR}"
echo "安装：sudo apt install ${DIST_DIR}/batng_box-*.deb"
