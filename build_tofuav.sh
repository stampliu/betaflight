#!/usr/bin/env bash
# ToFUAV Betaflight 编译脚本（Ubuntu/WSL 均可直接运行）
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
CONFIG="${CONFIG:-BETAFPVG473}"
JOBS="${JOBS:-$(nproc)}"

cd "$SCRIPT_DIR"

# Betaflight intentionally emits "norevision" for a dirty source tree.  That
# value is not a valid seven-character MSP build revision and makes a local
# firmware difficult for Configurator and our logs to identify.  Clean builds
# use the Git commit; custom builds use a deterministic hash of the base commits
# plus both the firmware and target-config patches.
if [[ -n "${BUILD_REVISION:-}" ]]; then
    build_revision="$BUILD_REVISION"
elif git diff --quiet HEAD -- && git -C src/config diff --quiet HEAD --; then
    build_revision="$(git rev-parse --short=7 HEAD)"
else
    build_revision="$({
        git rev-parse HEAD
        git diff --binary HEAD
        git -C src/config rev-parse HEAD
        git -C src/config diff --binary HEAD
    } | sha256sum | cut -c1-7)"
fi
if [[ ! "$build_revision" =~ ^[0-9a-f]{7}$ ]]; then
    echo "[ERROR] BUILD_REVISION 必须是 7 位小写十六进制字符，当前为: $build_revision" >&2
    exit 1
fi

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
make CONFIG="$CONFIG" REVISION="$build_revision" -j"$JOBS"

shopt -s nullglob
artifacts=(obj/betaflight_*_"$CONFIG".hex obj/betaflight_*_"$CONFIG".bin)
if ((${#artifacts[@]} == 0)); then
    echo "[ERROR] 编译完成但未在 obj/ 中找到 $CONFIG 固件。" >&2
    exit 1
fi

elf_files=(obj/main/betaflight_*_"$CONFIG".elf)
map_files=(obj/main/betaflight_*_"$CONFIG".map)
if ((${#elf_files[@]} != 1 || ${#map_files[@]} != 1)); then
    echo "[ERROR] 无法唯一定位 $CONFIG 的 ELF/MAP，不能验证固件身份。" >&2
    exit 1
fi

firmware_strings="$(strings "${elf_files[0]}")"
if ! grep -Fqx "$build_revision" <<<"$firmware_strings"; then
    echo "[ERROR] ELF 未包含预期的 MSP 构建修订号 $build_revision。" >&2
    exit 1
fi
if ! grep -Fqx "Betaflight $CONFIG" <<<"$firmware_strings"; then
    echo "[ERROR] ELF 未包含预期的 USB 产品标识 Betaflight $CONFIG。" >&2
    exit 1
fi
if ! grep -Fq "USBD_VCP_SerialStrDescriptor" "${map_files[0]}" || \
   ! grep -Fq "USBD_StringSerial" "${map_files[0]}"; then
    echo "[ERROR] 固件未链接基于 STM32 UID 的 USB 序列号描述符。" >&2
    exit 1
fi

echo "[OK] Betaflight 固件编译完成："
ls -lh "${artifacts[@]}"
echo "[OK] 固件身份：target=$CONFIG board_id=SG47 revision=$build_revision"
echo "[OK] USB 序列号：运行时由 STM32 96-bit UID 唯一生成"
sha256sum "${artifacts[@]}"
