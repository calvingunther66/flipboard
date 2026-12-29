#!/usr/bin/env bash
# Host test for board_link.cpp. Needs only a C++ compiler.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++11 -Wall -Wno-format-extra-args -Wno-format-security -fsanitize=address,undefined \
  -I "$here/stubs" -I "$here/.." "$here/test_board_link.cpp" "$here/../board_link.cpp" -o "$out/t"
"$out/t"
