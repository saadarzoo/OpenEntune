#!/bin/sh
# Build a writable USB flash-drive image from a prepared USB tree.
#
# Usage: scripts/make-usb-image.sh <usb-tree> <output.img.zip> [size-mib] [version]
#
# The image is a raw MBR disk image with one FAT32 LBA partition spanning the
# disk.  A 6960 MiB default fits nominal 8 GB flash drives while leaving room
# for the ~4 GB unit backup.  The output is a balenaEtcher extended archive:
#
#   output.img.zip
#   ├── output.img
#   └── .meta/
#       ├── manifest.json
#       └── image.bmap
#
# balenaEtcher uses image.bmap to flash and verify only mapped blocks.  Other
# tools can extract the .img and write it normally.
set -eu

SRC=${1:?usage: scripts/make-usb-image.sh <usb-tree> <output.img.zip> [size-mib] [version]}
OUT_ZIP=${2:?usage: scripts/make-usb-image.sh <usb-tree> <output.img.zip> [size-mib] [version]}
SIZE_MIB=${3:-6960}
VERSION=${4:-${IMAGE_VERSION:-v0.1.4}}

if [ ! -d "$SRC" ]; then
    echo "ERROR: USB tree not found: $SRC" >&2
    exit 1
fi
if [ "$SIZE_MIB" -lt 512 ]; then
    echo "ERROR: image size must be at least 512 MiB" >&2
    exit 1
fi
case "$VERSION" in
    *[!A-Za-z0-9._-]*|'')
        echo "ERROR: invalid version string: $VERSION" >&2
        exit 1
        ;;
esac
if ! command -v bmaptool >/dev/null; then
    echo "ERROR: bmaptool is required (install bmap-tools)" >&2
    exit 1
fi
if find "$SRC" \( -name authorized_keys -o -name openentune.conf -o -name '*.dump' -o -name '*.ifs' -o -name '*.log' \) -print | grep -q .; then
    echo "ERROR: USB tree contains private/config/dump/log content" >&2
    exit 1
fi
for f in boot.sh openentuned aa-app cp-app touch_diag entune-bootslot \
         ssh/start_ssh.sh ssh/dropbearmulti; do
    if [ ! -f "$SRC/$f" ]; then
        echo "ERROR: required USB payload file missing: $f" >&2
        exit 1
    fi
done

SUDO=
if [ "$(id -u)" -ne 0 ]; then
    if sudo -n true 2>/dev/null; then
        SUDO="sudo -n"
    else
        echo "ERROR: loop mount requires root or passwordless sudo" >&2
        exit 1
    fi
fi

OUT_DIR=$(CDPATH= cd -- "$(dirname "$2")" && pwd)
OUT_ZIP="$OUT_DIR/$(basename "$2")"
WORK="$OUT_DIR/.usb-image-work.$$"
MNT="$WORK/mnt"
META="$WORK/.meta"
MANIFEST="$META/manifest.json"
BMAP="$META/image.bmap"
OUT_BASE=$(basename "$OUT_ZIP")
case "$OUT_BASE" in
    *.img.bmap.zip) IMG_NAME="${OUT_BASE%.bmap.zip}" ;;
    *.zip) IMG_NAME="${OUT_BASE%.zip}" ;;
    *) IMG_NAME="$OUT_BASE.img" ;;
esac
IMG="$WORK/$IMG_NAME"
PART_OFFSET=$((2048 * 512))
SECTORS=$((SIZE_MIB * 2048))

cleanup() {
    if [ -d "$MNT" ] && mountpoint -q "$MNT" 2>/dev/null; then
        $SUDO umount "$MNT" || true
    fi
    if [ -n "${LOOP:-}" ]; then
        $SUDO losetup -d "$LOOP" 2>/dev/null || true
    fi
    rm -f "$IMG" "$BMAP" "$MANIFEST" "$OUT_ZIP.tmp" \
        "$WORK/src.sum" "$WORK/img.sum" "$WORK/src.files" "$WORK/img.files" \
        2>/dev/null || true
    rmdir "$META" "$MNT" "$WORK" 2>/dev/null || true
}
trap cleanup EXIT INT TERM

mkdir -p "$WORK" "$MNT" "$META"
truncate -s "${SIZE_MIB}M" "$IMG"

sfdisk --quiet --label dos "$IMG" <<EOF
unit: sectors

start=2048, type=c
EOF

$SUDO mkfs.vfat -F 32 -n OPENENTUNE -h 2048 --invariant \
    --offset=2048 "$IMG" >/dev/null

$SUDO mount -o "loop,offset=$PART_OFFSET,uid=$(id -u),gid=$(id -g),umask=022" \
    "$IMG" "$MNT"
cp -r "$SRC"/. "$MNT"/
sync
$SUDO umount "$MNT"

LOOP=$($SUDO losetup --find --show --offset "$PART_OFFSET" "$IMG")
$SUDO fsck.vfat -n "$LOOP" >/dev/null

# Verify the filesystem matches the source tree byte-for-byte.
$SUDO mount -o "ro,uid=$(id -u),gid=$(id -g),umask=022" "$LOOP" "$MNT"
( cd "$SRC" && find . -type f -print | LC_ALL=C sort | xargs sha256sum ) > "$WORK/src.sum"
( cd "$MNT" && find . -type f -print | LC_ALL=C sort | xargs sha256sum ) > "$WORK/img.sum"
diff -u "$WORK/src.sum" "$WORK/img.sum"
( cd "$SRC" && find . -mindepth 1 -printf '%P\n' | LC_ALL=C sort ) > "$WORK/src.files"
( cd "$MNT" && find . -mindepth 1 -printf '%P\n' | LC_ALL=C sort ) > "$WORK/img.files"
diff -u "$WORK/src.files" "$WORK/img.files"
$SUDO umount "$MNT"
$SUDO losetup -d "$LOOP"
LOOP=

# Generate the block map balenaEtcher uses to write/verify mapped blocks.
bmaptool create "$IMG" -o "$BMAP"
python3 - "$VERSION" "$MANIFEST" <<'PY'
import json
import sys

version, path = sys.argv[1], sys.argv[2]
with open(path, "w", encoding="utf-8") as f:
    json.dump({
        "name": "OpenEntune Entune 2.0 USB",
        "version": version,
    }, f, indent=2)
    f.write("\n")
PY

# Compress the raw image.  Zip64 is required because the uncompressed image
# is larger than 4 GiB even though its compressed size is small.
python3 - "$IMG" "$MANIFEST" "$BMAP" "$OUT_ZIP" <<'PY'
import os
import sys
import zipfile

img, manifest, bmap, out = sys.argv[1:5]
tmp = out + ".tmp"
with zipfile.ZipFile(tmp, "w", compression=zipfile.ZIP_DEFLATED,
                     compresslevel=6, allowZip64=True) as zf:
    zf.write(img, arcname=os.path.basename(img),
             compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
    zf.write(manifest, arcname=".meta/manifest.json",
             compress_type=zipfile.ZIP_DEFLATED)
    zf.write(bmap, arcname=".meta/image.bmap",
             compress_type=zipfile.ZIP_DEFLATED)
os.replace(tmp, out)
PY

echo "==> USB image archive: $OUT_ZIP"
ls -lh "$OUT_ZIP"
sha256sum "$OUT_ZIP"
python3 - "$BMAP" <<'PY'
import sys
import xml.etree.ElementTree as ET

root = ET.parse(sys.argv[1]).getroot()
print("==> bmap: {} mapped blocks of {} ({} bytes each, {} ranges)".format(
    root.findtext("MappedBlocksCount").strip(),
    root.findtext("BlocksCount").strip(),
    root.findtext("BlockSize").strip(),
    len(root.findall("BlockMap/Range")),
))
PY
echo "==> uncompressed image: $(basename "$IMG") (${SIZE_MIB} MiB)"
