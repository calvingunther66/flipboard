#!/usr/bin/env bash
# Host tests. They need a C++ compiler, no board.
#   test_board_link   the UART side of the tap, on its own
#   test_companion    MeshCore's real companion (MyMesh) with the tap, on a simulated
#                     radio. Uses the libraries PlatformIO fetched, so run ../build.sh first.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
mc="$here/../../vendor/MeshCore"
libs="$mc/.pio/libdeps/flipboard_lora_ble"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
CXX="${CXX:-g++}"; CC="${CC:-gcc}"
san="-g -fsanitize=address,undefined -fno-sanitize=vptr"

$CXX -std=c++11 -Wall -Wno-format-extra-args -Wno-format-security $san \
  -I "$here/stubs" -I "$here/.." "$here/test_board_link.cpp" "$here/../board_link.cpp" -o "$out/link"
"$out/link"

if [ ! -d "$libs/Crypto" ]; then
  echo "test_companion: SKIPPED, run ../build.sh first to fetch the libraries" >&2
  exit 1
fi

# Same companion settings as platformio.ini, with a short offline queue so it can be filled.
flags="-w $san -DFLIPBOARD_BOARD_LINK -DFILESYSTEM=SimFS -DMAX_CONTACTS=20 -DMAX_GROUP_CHANNELS=8
  -DOFFLINE_QUEUE_SIZE=16 -DLORA_FREQ=910.525 -DLORA_BW=62.5 -DLORA_SF=7"
inc=(-I "$here/sim" -I "$here/stubs" -I "$here/.." -I "$mc/src" -I "$mc/examples/companion_radio"
  -I "$mc/lib/ed25519" -I "$libs/Crypto" -I "$libs/base64/src")
cpp=("$here/test_companion.cpp" "$here/sim/crypto_rng.cpp" "$here/../board_link.cpp" "$mc/examples/companion_radio/MyMesh.cpp"
  "$mc"/src/{Dispatcher,Identity,Mesh,Packet,Utils}.cpp
  "$mc"/src/helpers/{AdvertDataHelpers,BaseChatMesh,CommonGpsPrefs,CommonRadioPrefs,ConfigSerializer,DynamicConfigSerializer,StaticPoolPacketManager,TransportKeyStore,TxtDataHelpers}.cpp
  "$libs"/Crypto/{AES128,AESCommon,BigNumberUtil,BlockCipher,Crypto,Curve25519,Ed25519,Hash,SHA256,SHA512}.cpp)

cd "$out"
pids=()
for f in "${cpp[@]}"; do $CXX -std=gnu++17 $flags "${inc[@]}" -c "$f" & pids+=($!); done
for f in "$mc"/lib/ed25519/*.c; do $CC -w -g -c "$f" -o "c_$(basename "$f" .c).o" & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done
$CXX $san *.o -o companion
./companion
