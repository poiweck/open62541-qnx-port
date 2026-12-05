#!/bin/sh
# Cross-build open62541 for QNX 8.0 x86_64. Requires QNX SDP 8.0 (qnxsdp-env.sh sourced).
set -e
: "${QNX800:?Set QNX800 to the SDP 8.0 installation directory}"
# shellcheck disable=SC1091
. "$QNX800/qnxsdp-env.sh"
mkdir -p build-qnx
cmake -S upstream -B build-qnx \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/qnx-x86_64-toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DUA_ARCHITECTURE=posix \
  -DUA_BUILD_EXAMPLES=ON
cmake --build build-qnx -j"$(nproc)"
