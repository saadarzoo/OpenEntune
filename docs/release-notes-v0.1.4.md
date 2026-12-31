# OpenEntune v0.1.4 — Entune 2.0 release (pre-release)

OpenEntune is an open platform for Toyota Entune head units running QNX
Neutrino.  This pre-release targets the **Entune 2.0 Panasonic 13.5CY
DRA74x** family; the verified reference unit is **`13TDANNA-DA11`**
(Toyota `86100-35412`, CQ-XT15EAAJ).  See
[entune-2.0-models.md](entune-2.0-models.md) for the complete confirmed
US/Mexico DRA74x model ID list.  Other model IDs in that family are untested
with OpenEntune; other Entune generations are unsupported.

## Fixes in v0.1.4

- **Boot-slot toggle and QSPI commit confirmation:** `entune-bootslot` now
  finds the newest committed `SHRN` boot record in the QSPI backup bank ring
  by sequence number and waits for the requested boot side to appear in a
  committed bank and remain stable.  The previous check required all eight
  64 KiB banks to have a 16-byte `0xEE` footer and hashed the entire uncached
  512 KiB QSPI window on each poll, which made Boot Slot Manager toggles take
  minutes.  `toggle`, `set`, `wait-commit`, and `op-toggle` now complete in
  under a second on the verified unit.
- **USB maintenance logging:** `op-toggle` now resolves the USB backup folder
  once and appends `maintenance.log` without revalidating the folder or
  `fsync()`ing the FAT32 log on every line, while preserving `MAINT BEGIN` /
  `MAINT RESULT` entries and progress status updates.

### Included from v0.1.3

- **`prog1` install free-space recovery:** during full install/hook on
  `prog1`, the root free-space check still runs first.  If it fails and
  `prog1`/`prog2` are identical stock images, and
  `/fs/sd0/VUPDATA_RESUME.BIN` is present, the USB menu offers to delete that
  file after confirmation and automatically retries the install.  Cancelling
  leaves the file and free space unchanged.

### Included from v0.1.2

- **Firmware 0167 support:** `openentuned` probes both pre-0167 and
  `13TDANNA-DA11_0167` `peripheral.exe` layouts when disabling/restoring the
  stock USB insertion callback for CarPlay handoff.
- **USB menu teardown fix:** removed `setsid()` from child processes and
  closed inherited file descriptors before `exec`.  Running **OPENENTUNE**
  from the USB menu no longer kills `ArtMsg_Server`/ACUA or triggers the stock
  service teardown cascade.
- **CarPlay touch handoff:** projection touch takeover is deferred until the
  AirPlay screen stream opens, keeping native touch usable during USB
  handoff, pairing, and Trust prompts.  Native touch is restored before the
  projection window is hidden on single HOME.
- **Single/double HOME:** single HOME requests native focus whenever a
  projection app is active; double HOME restores projected focus.
- **Control prioritization:** touch/focus/control IPC and video show/hide
  controls are ordered ahead of queued video/audio media.
- **HOME response latency fix:** `ScreenVideo::setVisible()` flushes the QNX
  Screen context after changing `SCREEN_PROPERTY_VISIBLE`.  This prevents a
  static CarPlay/Android Auto screen from leaving the last projection frame on
  the panel for ~1–1.5 s after single HOME (or delaying projection return on
  double HOME).
- **Focus-latency test helpers:** added `tools/screen_watch.c` and an opt-in
  synthetic HOME hook for `openentuned` (compiled only with
  `OPENENTUNE_TEST_HOOKS=1`; not present in release binaries).  See
  [tools/README.md](../tools/README.md).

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
[`openentune-entune-2.0-usb-v0.1.4.img.bmap.zip`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.img.bmap.zip)
for an 8 GB or larger USB flash drive.  Download it, then in balenaEtcher
choose **Flash from file** and select the downloaded ZIP.  Do not use **Flash
from URL**, because it does not use the bmap sparse mode.  The archive
contains `.meta/image.bmap` and `.meta/manifest.json` so Etcher writes and
verifies mapped blocks.  No manual FAT32 formatting, extraction, or file
copying is needed.  The manual FAT32 tarball is
[`openentune-entune-2.0-usb-v0.1.4.files.tar.gz`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.files.tar.gz).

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

- `openentune-entune-2.0-usb-v0.1.4.img.bmap.zip` — balenaEtcher extended
  bmap image for an 8 GB+ USB flash drive
- `openentune-entune-2.0-usb-v0.1.4.files.tar.gz` — manual FAT32 copy
  alternative

The v0.1.3, v0.1.2, and v0.1.1 releases and tags remain for source/history,
but their USB image assets have been withdrawn; use v0.1.4 for USB
installation.  Source is available from the `v0.1.4`, `v0.1.3`, `v0.1.2`,
`v0.1.1`, and historical `v0.1.0` tags.  No separate payload tarball or
separate checksum asset is published.  Stock firmware, vendor libraries,
dumps, and personal keys are not redistributed.

## SHA-256

```text
d2822b351d39be78fbf048a615c8f4a1f495976f5912ac48947d14e23f62c19d  openentune-entune-2.0-usb-v0.1.4.img.bmap.zip
25aee2553e9fcdf1cfd1a5a819a25ed79634559a000903c34402b898b3ad68d8  openentune-entune-2.0-usb-v0.1.4.files.tar.gz
```

## License

OpenEntune is licensed under **GPL-3.0-only**; see `LICENSE` and `NOTICE.md`.
`apps/carplay/` remains a separate GPL-3.0-only component; third-party
components retain their licenses (see `licenses/` and `apps/carplay/NOTICE.md`).