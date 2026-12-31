#!/bin/sh
# Assemble the public Entune 2.0 USB release asset for a tagged version.
#
# Usage: scripts/make-release.sh v0.1.4
# Requires the tagged commit to be clean and the binaries already built in
# $OPENENTUNE_BUILD, bmap-tools, dosfstools, and loop-mount privileges (sudo)
# for the balenaEtcher USB image.  No personal SSH key or payload tarball is
# produced.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
if [ -z "${OPENENTUNE_ROOT:-}" ]; then
    . "$ROOT/scripts/env.sh"
fi
: "${OPENENTUNE_BUILD:?source scripts/env.sh first}"

VERSION=${1:?usage: scripts/make-release.sh <tag, e.g. v0.1.4>}
if [ -n "$(git -C "$ROOT" status --porcelain)" ]; then
    echo "ERROR: working tree is not clean" >&2
    exit 1
fi
if ! git -C "$ROOT" rev-parse -q --verify "refs/tags/$VERSION" >/dev/null; then
    echo "ERROR: tag $VERSION does not exist" >&2
    exit 1
fi

unset AUTHORIZED_KEYS || true
RELEASE_DIR=${RELEASE_DIR:-$OPENENTUNE_BUILD/release/$VERSION}
USB_OUT="$RELEASE_DIR/usb-stick"
USB_TARBALL="$RELEASE_DIR/openentune-entune-2.0-usb-$VERSION.files.tar.gz"
USB_IMAGE="$RELEASE_DIR/openentune-entune-2.0-usb-$VERSION.img.bmap.zip"
mkdir -p "$RELEASE_DIR"

USB_OUT="$USB_OUT" USB_TARBALL="$USB_TARBALL" \
    sh "$ROOT/scripts/package-usb.sh"

if tar -tzf "$USB_TARBALL" | grep -E '(^|/)(authorized_keys|openentune\.conf)$|\.(dump|ifs|log)$'; then
    echo "ERROR: release archive contains private/config/dump/log content" >&2
    exit 1
fi
if ! tar -tzf "$USB_TARBALL" | grep -qx './boot.sh'; then
    echo "ERROR: release archive is missing required USB payload boot.sh" >&2
    exit 1
fi

sh "$ROOT/scripts/make-usb-image.sh" "$USB_OUT" "$USB_IMAGE" 6960 "$VERSION"

(
    cd "$RELEASE_DIR"
    sha256sum "openentune-entune-2.0-usb-$VERSION.files.tar.gz" \
        "openentune-entune-2.0-usb-$VERSION.img.bmap.zip" > SHA256SUMS
)

echo "==> release directory: $RELEASE_DIR"
ls -l "$RELEASE_DIR"
cat "$RELEASE_DIR/SHA256SUMS"
