#!/usr/bin/env bash
# Build the LoRa32 V3 firmware. Extra arguments go to "pio run", for example:
#   ./build.sh                                  compile
#   ./build.sh -t mergebin                      also make firmware-merged.bin
#   ./build.sh -t upload --upload-port <PORT>   flash over USB-C
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
exec pio run -d "$here/../vendor/MeshCore" -c "$here/platformio.ini" -e flipboard_lora_ble "$@"
