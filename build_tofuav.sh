#!/usr/bin/env bash
# ToFUAV Betaflight 编译脚本（Ubuntu/WSL 均可直接运行）
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
CONFIG="${CONFIG:-BETAFPVG473}"
JOBS="${JOBS:-$(nproc)}"

cd "$SCRIPT_DIR"

# 仓库中已有正确版本时直接使用；否则让 Betaflight 下载/安装。
if [[ ! -x tools/arm-gnu-toolchain-13.3.rel1-x86_64-arm-none-eabi/bin/arm-none-eabi-gcc ]]; then
    echo "[INFO] 安装 Betaflight 所需 Arm GCC 工具链..."
    make arm_sdk_install
fi

if [[ "${CLEAN:-0}" == "1" ]]; then
    echo "[INFO] 清理 $CONFIG 的旧产物..."
    make "${CONFIG}_clean"
fi

echo "[INFO] 编译 Betaflight CONFIG=$CONFIG（并行度 $JOBS）..."
make CONFIG="$CONFIG" -j"$JOBS"

shopt -s nullglob
artifacts=(obj/betaflight_*_"$CONFIG".hex obj/betaflight_*_"$CONFIG".bin)
if ((${#artifacts[@]} == 0)); then
    echo "[ERROR] 编译完成但未在 obj/ 中找到 $CONFIG 固件。" >&2
    exit 1
fi

echo "[OK] Betaflight 固件编译完成："
ls -lh "${artifacts[@]}"
