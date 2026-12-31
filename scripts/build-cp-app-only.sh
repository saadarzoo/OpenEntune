#!/bin/sh
# Build cp-app alone: no libscreen.so.1, no stock IFS, no Android Auto app.
# Meant to run as root inside the qnx65-armv7-toolchain:8.5 container with the
# repository mounted (see .github/workflows/cp-app.yml):
#
#   docker run --rm -v "$PWD":/src qnx65-armv7-toolchain:8.5 \
#       sh scripts/build-cp-app-only.sh
#
# Output: dist/cp-app (stripped) and dist/SHA256SUMS
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$ROOT"
OPENENTUNE_ROOT=$ROOT
# the 8.5 image has no ntoarmv7-gcc, only the full target name
CROSS=${CROSS:-arm-unknown-nto-qnx6.5.0eabi}
. "$ROOT/scripts/env.sh"

if ! command -v patch >/dev/null || ! command -v python3 >/dev/null ||
   ! command -v curl >/dev/null; then
    apt-get update
    apt-get install -y --no-install-recommends ca-certificates curl patch perl python3
fi

MBEDTLS=mbedtls-2.28.8
MBEDTLS_URL=https://github.com/Mbed-TLS/mbedtls/archive/refs/tags/v2.28.8.tar.gz
MBEDTLS_SHA256=4fef7de0d8d542510d726d643350acb3cdb9dc76ad45611b59c9aa08372b4213
mkdir -p "$OPENENTUNE_TP/downloads"
if [ ! -f "$OPENENTUNE_TP/$MBEDTLS/.cp-app-ready" ]; then
    tgz=$OPENENTUNE_TP/downloads/$MBEDTLS.tar.gz
    curl -fL --retry 3 -o "$tgz" "$MBEDTLS_URL"
    echo "$MBEDTLS_SHA256  $tgz" | sha256sum -c -
    rm -rf "${OPENENTUNE_TP:?}/$MBEDTLS"
    tar -xzf "$tgz" -C "$OPENENTUNE_TP"
    patch -d "$OPENENTUNE_TP/$MBEDTLS" -p1 < "$ROOT/libs/patches/$MBEDTLS-x509-timezone.patch"
    touch "$OPENENTUNE_TP/$MBEDTLS/.cp-app-ready"
fi

sh scripts/build-mbedtls.sh
sh scripts/fetch-cp-deps.sh
sh scripts/build-cp-deps.sh
sh scripts/build-cp-app.sh

mkdir -p dist
cp "$OPENENTUNE_BUILD/cp-app/cp-app.stripped" dist/cp-app
# snd-probe: beeps on every sound output (tools/snd_probe.c)
"$CROSS-gcc" -std=gnu99 -O2 -include stddef.h -mcpu=cortex-a15 -mfpu=neon-vfpv4 -mfloat-abi=softfp \
    -o dist/snd-probe tools/snd_probe.c -L"$QNX_TARGET/armle-v7/lib" -l:libasound.so.2 -lm
"$CROSS-strip" dist/snd-probe
(cd dist && sha256sum cp-app snd-probe > SHA256SUMS && cat SHA256SUMS)
