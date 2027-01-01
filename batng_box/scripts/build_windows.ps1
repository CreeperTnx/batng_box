# Windows 构建脚本（PowerShell）：生成 .exe 安装包（NSIS）
# 依赖：Visual Studio 2022 (MSVC)、CMake、Ninja、Python 3（安装 aqtinstall）
$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$Build = Join-Path $Root "build-win"
$Dist = Join-Path $Root "dist"
$QtVersion = "6.6.3"
$QtDir = Join-Path $Root ".qt"

Write-Host "==> 准备 Qt $QtVersion (msvc2019_64)"
if (-not (Test-Path $QtDir)) {
    python -m pip install --quiet aqtinstall
    python -m aqt install-qt windows desktop $QtVersion win64_msvc2019_64 -O $QtDir
}
$QtPrefix = Join-Path $QtDir "$QtVersion\msvc2019_64"

Write-Host "==> 配置 CMake"
cmake -S $Root -B $Build -G Ninja `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_PREFIX_PATH=$QtPrefix

cmake --build $Build --parallel

Write-Host "==> 部署 Qt 运行库 (windeployqt)"
$Exe = Join-Path $Build "batng_box.exe"
& (Join-Path $QtPrefix "bin\windeployqt.exe") --release --no-translations --compiler-runtime $Exe

Write-Host "==> 生成 NSIS 安装包"
Push-Location $Build
cpack -G NSIS
Pop-Location

New-Item -ItemType Directory -Force -Path $Dist | Out-Null
Move-Item "$Build\*.exe" $Dist -Force
Write-Host "==> 产物：$Dist"
