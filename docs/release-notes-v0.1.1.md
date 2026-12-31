# OpenEntune v0.1.1 — Entune 2.0 release (pre-release)

> **USB image assets withdrawn:** The v0.1.1 USB artifacts have been removed.
> Use the [v0.1.4 pre-release](https://github.com/ColtB45/OpenEntune/releases/tag/v0.1.4)
> for USB installation.  This page and the v0.1.1 source tag are retained for
> historical reference.

OpenEntune is an open platform for Toyota Entune head units running QNX
Neutrino.  This first pre-release targets the **Entune 2.0 Panasonic 13.5CY
DRA74x** family; the verified reference unit is **`13TDANNA-DA11`**
(Toyota `86100-35412`, CQ-XT15EAAJ).  See
[entune-2.0-models.md](entune-2.0-models.md) for the complete confirmed
US/Mexico DRA74x model ID list.  Other model IDs in that family are untested
with OpenEntune; other Entune generations are unsupported.

## Fixes in v0.1.1

- Fixed USB release packaging to include the required root-level `boot.sh`
  payload boot script.  Without it, **MANAGE INSTALLATION** reported
  `USB PAYLOAD: INCOMPLETE` / `BOOT.SH` and disabled installation.
- Added packaging validation so USB tarballs and balenaEtcher images refuse to
  build if any required payload file (including `boot.sh`) is missing.
- Existing `v0.1.0` tag and source remain available; `v0.1.0` binary release
  assets were withdrawn.

## Highlights

- **Android Auto (`aa-app`)** over USB/AOAP using aasdk, mbedTLS, protobuf, and
  the shared OpenEntune platform services.
- **Apple CarPlay (`cp-app`)** wired client: USB `0x52` handoff, CDC-NCM/lwIP,
  lockdown pairing/TLS, MFi iAP2 authentication, AirPlay video, aligned
  800x480 touch, unplug/replug recovery, APPS selector, and HOME
  native/projected focus.
- **`openentuned` platform daemon:** ACUA touch/keys, focus/selector, QNX
  Screen video pipeline, ALSA playback, Sound.exe/ECNR microphone capture,
  USB arbitration, and the AF_UNIX platform API.
- **USB stock-unit menu (`entune-menu`):**
  - Backup unit (logs, RAM, QSPI NOR, eMMC, both boot-slot images).
  - Run OpenEntune from USB.
  - Two-page System Info: live per-core/overall CPU, memory, persistent
    writable storage used/free, active/next boot slot, and identity/firmware.
  - Boot Slot Manager: toggle next slot, back up either slot, restore the
    passive slot from a verified backup.
  - Manage Installation: install/update/reinstall payload, build a hooked
    boot image from the unit's uncompressed stock image, and uninstall
    (including restoring stock `prog1` from an unhooked `prog2`).
- **Automatic boot-counter maintenance:** `openentuned` runs a guarded
  `entune-bootslot auto-maintain` after healthy startup when near the IPL
  cycle threshold, without changing a pending slot switch.
- **Touch Diagnostic** and shared 5×7 font across diagnostics and menus.
- **Optional SSH:** `start_ssh.sh` brings up Dropbear in passwordless root
  mode on `10.1.1.47` when ASIX USB Ethernet is available.  No SSH key file is
  bundled.

## Support status

| Feature | Status |
| :--- | :--- |
| Entune 2.0 13.5CY DRA74x (verified on `13TDANNA-DA11`) | Verified on DA11; other model IDs untested |
| Android Auto (`aa-app`) | Working / verified / needs testing |
| Apple CarPlay (`cp-app`) | Working / bench-verified / needs testing |
| Other Entune generations | Unsupported |
| Backup camera | Not implemented |

**Needs testing:**
- **Other Entune 2.0 model IDs:** the other confirmed US/Mexico DRA74x model
  IDs in [entune-2.0-models.md](entune-2.0-models.md) are untested with
  OpenEntune.
- **Android Auto:** boot-time auto-connect needs broader phone testing. Some
  phones (Pixel 8 Pro on Android 17) do not auto-connect after a unit reboot
  and must be unplugged/replugged.
- **CarPlay:** all testing has been with an iPhone XS on iOS 18; iOS 19+ needs
  testing.
- **Both:** real amplifier/speaker and microphone/ECNR hardware validation.

## Install

See [install.md](install.md) for full instructions.  The primary artifact is
the balenaEtcher image
[`openentune-entune-2.0-usb-bmap-v0.1.1.img.zip`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.1/openentune-entune-2.0-usb-bmap-v0.1.1.img.zip)
for an 8 GB or larger USB flash drive.  Download it, then in balenaEtcher
choose **Flash from file** and select the downloaded ZIP.  Do not use **Flash
from URL**, because it does not use the bmap sparse mode.  The archive
contains `.meta/image.bmap` and `.meta/manifest.json` so Etcher writes and
verifies mapped blocks.  No manual FAT32 formatting, extraction, or file
copying is needed.  The manual FAT32 tarball is
[`openentune-entune-2.0-usb-files-v0.1.1.tar.gz`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.1/openentune-entune-2.0-usb-files-v0.1.1.tar.gz).

Once the USB drive is written, boot the unit, optionally run **BACKUP UNIT**,
then use **MANAGE INSTALLATION → INSTALL / UPDATE** and reboot.  Keep the USB
drive attached during install and keep the unit backup for recovery.

## Known limitations

- Only the verified Entune 2.0 DRA74x target `13TDANNA-DA11` is validated;
  other Entune 2.0 model IDs in [entune-2.0-models.md](entune-2.0-models.md)
  are untested, and other Entune generations are unsupported.
- Wired CarPlay on iOS 18 (iPhone XS) only; iOS 19+ untested.
- Real amplifier/speaker and microphone/ECNR hardware validation remains.
- Android Auto boot-time auto-connect varies by phone (Pixel 8 Pro/Android 17
  requires unplug/replug after a unit reboot).
- Boot-image creation supports uncompressed QNX IFS images that contain the
  expected `fs/sd0/start.sh` USB-launcher anchor; compressed or unsupported
  layouts abort without changes.
- Backup camera is not implemented.

## Artifacts

- `openentune-entune-2.0-usb-bmap-v0.1.1.img.zip` — balenaEtcher extended
  bmap image for an 8 GB+ USB flash drive
- `openentune-entune-2.0-usb-files-v0.1.1.tar.gz` — manual FAT32 copy
  alternative

The `v0.1.0` binary release assets were withdrawn because the USB package was
missing the required root-level `boot.sh`; `v0.1.1` includes the packaging fix.
Source is available from the `v0.1.1` git tag (and the historical `v0.1.0`
tag).  No separate payload tarball or separate checksum asset is published.
Stock firmware, vendor libraries, dumps, and personal keys are not
redistributed.

## SHA-256

```text
6e26f4c0fe10cd70d5fbbb62a8ecc67d778cb3c9541d845f3ee119e5edfef492  openentune-entune-2.0-usb-bmap-v0.1.1.img.zip
647999552a69bcc0e0a764419c5a84014f9f06ac9968f0a6a1a62819c26d51b1  openentune-entune-2.0-usb-files-v0.1.1.tar.gz
```

## License

OpenEntune is licensed under **GPL-3.0-only**; see `LICENSE` and `NOTICE.md`.
`apps/carplay/` remains a separate GPL-3.0-only component; third-party
components retain their licenses (see `licenses/` and `apps/carplay/NOTICE.md`).
