#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
out="${TMPDIR:-/tmp}/es5510-factory-runtime-test"
mkdir -p "$out"
for diagnostics in 1 0; do
  g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic \
    -DTROLLFX_ENABLE_ES5510_DIAGNOSTICS="$diagnostics" \
    -I"$root/include" -I"$root/src" \
    "$root/tests/test_es5510_factory_runtime.cpp" \
    "$root/src/es5510_factory_runtime.cpp" "$root/src/es5510.cpp" \
    "$root/src/room_effect_controller.cpp" \
    "$root/src/small_plate_effect_controller.cpp" \
    "$root/src/factory_program_controller.cpp" \
    -o "$out/test-es5510-factory-runtime-$diagnostics"
  "$out/test-es5510-factory-runtime-$diagnostics"
done
