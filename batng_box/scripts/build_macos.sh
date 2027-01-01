#!/usr/bin/env bash
# macOS 构建脚本：生成 .app 与 .dmg
# 支持两种 Qt 来源：Homebrew (brew install qt) 或 aqtinstall 安装到 ~/.qt
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build-mac"
DIST_DIR="${ROOT}/dist"

# ---------------------------------------------------------------- 定位 Qt
if [ -n "${QT_PREFIX:-}" ] && [ -d "${QT_PREFIX}" ]; then
    echo "==> 使用环境变量指定的 Qt: ${QT_PREFIX}"
elif command -v brew >/dev/null 2>&1 && brew list qt >/dev/null 2>&1; then
    QT_PREFIX="$(brew --prefix qt)"
    echo "==> 使用 Homebrew Qt: ${QT_PREFIX}"
elif [ -d "${HOME}/.qt" ]; then
    QT_PREFIX="$(find "${HOME}/.qt" -maxdepth 2 -type d -name macos | sort | tail -1)"
    echo "==> 使用 aqtinstall Qt: ${QT_PREFIX}"
else
    echo "未找到 Qt。请任选一种方式安装："
    echo "  brew install qt"
    echo "  python3 -m pip install --user aqtinstall && python3 -m aqt install-qt mac desktop 6.6.3 clang_64 -O ~/.qt"
    exit 1
fi

if ! command -v cmake >/dev/null 2>&1; then
    export PATH="$(python3 -m site --user-base 2>/dev/null)/bin:${PATH}"
fi

# ---------------------------------------------------------------- 应用图标
if [ -f "${ROOT}/resources/icons/app-512.png" ]; then
    ICONSET="${BUILD_DIR}/app.iconset"
    mkdir -p "${ICONSET}"
    for size in 16 32 64 128 256 512; do
        sips -z $size $size "${ROOT}/resources/icons/app-512.png" --out "${ICONSET}/icon_${size}x${size}.png" >/dev/null
        sips -z $((size * 2)) $((size * 2)) "${ROOT}/resources/icons/app-512.png" \
            --out "${ICONSET}/icon_${size}x${size}@2x.png" >/dev/null
    done
    iconutil -c icns "${ICONSET}" -o "${ROOT}/resources/icons/app.icns" 2>/dev/null || true
fi

# ---------------------------------------------------------------- 构建
echo "==> 构建"
cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="${QT_PREFIX}"
cmake --build "${BUILD_DIR}" --parallel

echo "==> 部署 Qt 框架"
"${QT_PREFIX}/bin/macdeployqt" "${BUILD_DIR}/batng_box.app" -always-overwrite

echo "==> 打包 DMG"
mkdir -p "${DIST_DIR}"
(cd "${BUILD_DIR}" && cpack -G DragNDrop)
mv "${BUILD_DIR}"/*.dmg "${DIST_DIR}/" 2>/dev/null || true

echo "==> 产物"
ls -lh "${DIST_DIR}"
