#!/usr/bin/env bash
# macOS 构建脚本：生成 .app 与 .dmg
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build-mac"
DIST_DIR="${ROOT}/dist"

if ! command -v brew >/dev/null 2>&1; then
    echo "请先安装 Homebrew：https://brew.sh"
    exit 1
fi
if ! brew list qt >/dev/null 2>&1; then
    brew install qt
fi
QT_PREFIX="$(brew --prefix qt)"

echo "==> 生成 .icns"
if [ -f "${ROOT}/resources/icons/app-512.png" ]; then
    ICONSET="${BUILD_DIR}/app.iconset"
    mkdir -p "${ICONSET}"
    for size in 16 32 64 128 256 512; do
        sips -z $size $size "${ROOT}/resources/icons/app-512.png" --out "${ICONSET}/icon_${size}x${size}.png" >/dev/null
        sips -z $((size * 2)) $((size * 2)) "${ROOT}/resources/icons/app-512.png" \
            --out "${ICONSET}/icon_${size}x${size}@2x.png" >/dev/null
    done
    iconutil -c icns "${ICONSET}" -o "${ROOT}/resources/icons/app.icns"
fi

echo "==> 构建"
cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="${QT_PREFIX}"
cmake --build "${BUILD_DIR}" --parallel

echo "==> 部署 Qt 框架"
"${QT_PREFIX}/bin/macdeployqt" "${BUILD_DIR}/batng_box.app" -always-overwrite

echo "==> 打包 DMG"
mkdir -p "${DIST_DIR}"
(cd "${BUILD_DIR}" && cpack)

echo "==> 产物：${DIST_DIR}"
