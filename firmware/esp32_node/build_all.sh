#!/usr/bin/env bash
set -euo pipefail

export PATH="/workspace/flipper-boards/tools/cmake-venv/bin:$PATH"
export IDF_PATH=/workspace/esp32-mesh/.esp-idf
source /workspace/esp32-mesh/.esp-idf/export.sh >/dev/null 2>&1

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ART_DIR="$SCRIPT_DIR/../artifacts"
mkdir -p "$ART_DIR"

build_role() {
    local role="$1"
    local cfg="$2"
    local bdir="/tmp/esp32_build_${role}"
    echo "=== Building esp32_${role} ==="
    rm -rf "$bdir"
    idf.py -C "$SCRIPT_DIR" -B "$bdir" \
        -DSDKCONFIG="$bdir/sdkconfig" \
        -DSDKCONFIG_DEFAULTS="$SCRIPT_DIR/sdkconfig.defaults;$SCRIPT_DIR/$cfg" \
        set-target esp32s3
    idf.py -C "$SCRIPT_DIR" -B "$bdir" \
        -DSDKCONFIG="$bdir/sdkconfig" \
        -DSDKCONFIG_DEFAULTS="$SCRIPT_DIR/sdkconfig.defaults;$SCRIPT_DIR/$cfg" \
        build

    cp "$bdir/flipper_esp32_node.bin" "$ART_DIR/esp32_${role}.bin"
    cp "$bdir/bootloader/bootloader.bin" "$ART_DIR/esp32_${role}_bootloader.bin"
    cp "$bdir/partition_table/partition-table.bin" "$ART_DIR/esp32_${role}_partition-table.bin"

    esptool.py --chip esp32s3 merge_bin -o "$ART_DIR/esp32_${role}_merged.bin" \
        --flash_mode qio --flash_size 16MB \
        0x0 "$bdir/bootloader/bootloader.bin" \
        0x8000 "$bdir/partition_table/partition-table.bin" \
        0x20000 "$bdir/flipper_esp32_node.bin"
    echo "=== Built $ART_DIR/esp32_${role}.bin and esp32_${role}_merged.bin ==="
}

build_role a sdkconfig.role_a
build_role b sdkconfig.role_b
ls -lh "$ART_DIR"/esp32_*.bin
