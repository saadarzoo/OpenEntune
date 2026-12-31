# Installing OpenEntune v0.1.4 (Entune 2.0)

This guide installs the OpenEntune **v0.1.4** USB release on the verified
Panasonic 13.5CY DRA74x Entune 2.0 head unit (`13TDANNA-DA11`).  The
pre-release provides a ready-to-flash balenaEtcher image and a manual USB file
tarball.  No build toolchain or computer-side build is required.

> **Pre-release notice:** v0.1.4 is a pre-release.  Android Auto and
> wired CarPlay are working, but real amplifier/speaker and microphone/ECNR
> hardware validation, CarPlay iOS 19+ testing, and broader Android Auto
> boot-time auto-connect testing remain.  See
> [release-notes-v0.1.4.md](release-notes-v0.1.4.md) and the
> [support status](../README.md#support-status).

## Requirements and safety

- **Target:** Entune 2.0 Panasonic 13.5CY DRA74x family.  The v0.1.4 release
  is verified only on `13TDANNA-DA11` (Toyota `86100-35412`, CQ-XT15EAAJ).
  The other confirmed US/Mexico DRA74x model IDs in
  [entune-2.0-models.md](entune-2.0-models.md) belong to the same family but
  are untested—back up first.  Do not use this release on other Entune
  generations (including the older 13CY / Jacinto 5 units).
- **USB drive:** 8 GB or larger flash drive.  The release image creates a
  FAT32 partition with about 6.8 GiB free; the optional unit backup needs
  about 4 GB free.  Writing the image erases the entire flash drive.
- **Power:** Do not power off the unit or unplug the USB drive during backup,
  install, update, or uninstall.
- **Backup:** Back up the unit before installing; the installer changes the
  hooked boot slot (`/prog1/secondary.ifs`) and persistent storage
  (`/fs/sd0/p6/openentune`).
- **SSH security:** The bundled `start_ssh.sh` starts Dropbear in passwordless
  root mode on `10.1.1.47` when an ASIX USB Ethernet adapter is present.  Use
  SSH only on a trusted/isolated network.  No SSH key file is included or
  required.

## Before you begin: update stock firmware first

Before preparing the USB drive or installing OpenEntune, make sure your
Entune head unit is on the latest available **official Toyota/Panasonic stock
firmware** for its exact model ID.

- For the verified `13TDANNA-DA11` unit and the other 2016–2020 Panasonic
  13.5CY Entune 2.0 models, the latest known official firmware releases are
  the files in Toyota **T-SB-0045-22 Rev1** (April 29, 2022; revised June 3,
  2022).  No newer Entune 2.0 firmware update bulletin has been identified,
  and Toyota retired Entune App Suite services in October 2023.
- Check the unit's model ID and current software version before updating and
  compare the model ID with [entune-2.0-models.md](entune-2.0-models.md).
  Do not install a `.kwi` file intended for a different model ID.
- Let the stock update complete and confirm the unit boots and operates
  normally before proceeding.
- OpenEntune does not supply firmware files or automate manufacturer
  firmware updates, and does not implement firmware-update slot swapping.
  Use Toyota/dealer/TIS or the official Toyota firmware update process;
  some final Entune 2.0 files are only available through TIS/dealer service.
- If a newer stock firmware version than the final known T-SB-0045-22 set is
  present on your unit, treat the combination as untested: use the USB-only
  menu and back up the unit before installing.
- If OpenEntune is already installed, a later stock firmware update may
  overwrite the hooked `/prog1/secondary.ifs`; verify and re-apply the hook
  only after confirming the new stock image is supported.  See
  [deployment.md#firmware-updates](deployment.md#firmware-updates).

## 1. Prepare the USB drive

### Option A — balenaEtcher from the USB image (recommended)

No manual formatting, extraction, or file copying is needed.  The release
`.img.zip` is a balenaEtcher extended archive containing a raw FAT32 USB
image plus `.meta/image.bmap` for block-map flashing and verification.

Obtain the ZIP first and select it locally in Etcher.  Do not use Etcher's
**Flash from URL** feature: the URL source does not use the bmap sparse mode.

1. Install [balenaEtcher](https://etcher.balena.io/).
2. Download
   [`openentune-entune-2.0-usb-v0.1.4.img.bmap.zip`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.img.bmap.zip)
   from the [v0.1.4 pre-release](https://github.com/ColtB45/OpenEntune/releases/tag/v0.1.4).
   Do **not** extract the ZIP.
3. Insert an 8 GB or larger USB flash drive.  **Warning:** writing the image
   erases the entire drive.
4. In balenaEtcher choose **Flash from file** and select the downloaded
   `openentune-entune-2.0-usb-v0.1.4.img.bmap.zip`.
5. Select the USB drive as the target and click **Flash**.  Wait for flashing
   and validation to complete before removing the drive.
6. The drive is ready: it contains the OpenEntune USB tree at its root and
   about 6.8 GiB of free FAT32 space for the unit backup.  Do not format or
   extract the image manually.

You can verify the downloaded `.img.zip` against the SHA-256 listed in the
[v0.1.4 release notes](release-notes-v0.1.4.md) before flashing.  Alternatively, extract the `.img` and write it
with Rufus in **DD Image** mode or Win32DiskImager.

### Option B — manual FAT32 copy from the tarball (alternative)

1. Download
   [`openentune-entune-2.0-usb-v0.1.4.files.tar.gz`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.files.tar.gz)
   from the [v0.1.4 pre-release](https://github.com/ColtB45/OpenEntune/releases/tag/v0.1.4).
2. Verify the archive against the SHA-256 listed in the
   [v0.1.4 release notes](release-notes-v0.1.4.md) (for example,
   `sha256sum openentune-entune-2.0-usb-v0.1.4.files.tar.gz` on Linux).
3. Format the USB drive as FAT32.
4. Extract the **contents** of the archive into the **root** of the USB drive.
   The root should contain:

   ```text
   HfofshbSnnk.ti
   USB-README.txt
   LICENSE
   NOTICE.md
   entune-menu
   backup.sh
   boot.sh
   openentuned
   aa-app
   cp-app
   touch_diag
   entune-bootslot
   ssh/start_ssh.sh
   ssh/dropbearmulti
   licenses/
   ```

   Do not put the files inside an extra subdirectory.  Keep the root-level
   `boot.sh` file: **MANAGE INSTALLATION** requires it and reports
   `USB PAYLOAD: INCOMPLETE` / `BOOT.SH` if it is missing.
5. No `authorized_keys` file is needed.  If an old one exists on the drive,
   remove it; the release intentionally does not include one.

## 2. Start the USB menu

1. With the unit powered off or before restarting, insert the USB drive.
2. Power on or reboot the unit.
3. Wait about 30 seconds.  Stock `start.sh` checks for
   `/fs/U0/HfofshbSnnk.ti` and launches the OpenEntune USB menu over the stock
   HMI.
4. The **OPENENTUNE USB** screen appears.  Touch input is temporarily taken
   over by the menu and restored when the menu exits.

## 3. Back up the unit first (strongly recommended)

1. Select **BACKUP UNIT**.
2. Review the confirmation and select **START**.
3. Keep the unit and USB connected.  The backup takes roughly 15 minutes and
   writes `/fs/U0/<Platform>_<serial>/` on the USB drive, including logs,
   QSPI/eMMC dumps, and both boot-slot images.
4. When complete, select **BACK TO MENU** or **SHUTDOWN UNIT**.

Keep this backup.  It contains the recovery data and slot manifests used by
the Boot Slot Manager.  If you updated the stock firmware first, this backup
also preserves the updated stock image.

## 4. Install OpenEntune

1. From the USB menu, select **MANAGE INSTALLATION**.
2. Check the status lines:
   - `P6 PAYLOAD`: `ABSENT` (fresh install) or `INSTALLED` (update)
   - `PROG1` / `PROG2`: `STOCK`, `HOOKED`, or `UNKNOWN`
   - `ACTIVE`, `NEXT`, `COUNTER`
   - `USB PAYLOAD`: `READY`
3. Select **INSTALL / UPDATE**.

The installer chooses the safe path automatically:

- **`PROG1` is already hooked:** installs/updates the p6 payload only, then
  sets next boot to `prog1`.  Existing `carplay/` pairing state and existing
  `openentune.conf` are preserved if the USB does not provide replacements.
- **`PROG1` is stock and both slots are identical, active slot is `prog2`:**
  builds a hooked `prog1` from the unit's stock `/prog2/secondary.ifs`,
  verifies it, writes it to `/prog1/secondary.ifs`, installs the p6 payload,
  and sets next boot to `prog1`.
- **`PROG1` is stock, both slots are identical, active slot is `prog1`:**
  the installer alerts that it must boot from `prog2` before writing hooked
  `prog1`.  Confirm **SWITCH TO PROG2**, allow the reboot, then return to the
  USB menu and start **MANAGE INSTALLATION → INSTALL / UPDATE** again from
  `prog2`.
- **Slots differ, IFS is compressed/unsupported, free space is insufficient,
  or the USB log folder is unavailable:** the installer aborts without
  changing the boot image or payload.

4. Confirm the prompt and keep power and USB connected during progress.
5. On **INSTALL COMPLETE**, select the confirmed **REBOOT UNIT** button (or
   **BACK TO MENU** to reboot later).  If install completed but the boot slot
   could not be confirmed, the screen reports **INSTALLED; NEXT BOOT NOT SET**;
   use **BOOT SLOT** in the menu to check/set the next slot before rebooting.

Installation logs are written to
`<Platform>_<serial>/logs/maintenance.log` on the USB drive and
`/tmp/entune-maint.log` on the unit.

## 5. First boot and use

After reboot, the hooked slot starts `boot.sh`, which starts optional SSH and
`openentuned` from `/fs/sd0/p6/openentune/`.

- Plug in an Android phone for Android Auto.
- Double-APPS opens the OpenEntune selector: **Android Auto**, **CarPlay**,
  **Touch Diagnostic**, **Parked Mode**, **System Info**, **Reboot Unit**, and
  **Boot Slot**.
- For wired CarPlay, connect an iPhone and select **CarPlay** (or let the
  selector detect it after connection).
- **System Info → STATUS** shows live CPU, memory, persistent storage, and
  boot slot/counter.  **IDENTITY** shows firmware/serial data.
- **Boot Slot** backs up either slot, toggles next boot, and restores the
  passive slot from a verified backup.

Logging defaults to warning/error.  Set `OPENENTUNE_LOG_LEVEL=info` (or
`verbose`) for lifecycle diagnostics; see [entune-2.0.md](entune-2.0.md).

## 6. Updating / reinstalling

Boot a newer USB release, open **MANAGE INSTALLATION**, and select
**INSTALL / UPDATE**.  Reinstalling/updating the payload preserves existing
`carplay/` state and existing `openentune.conf` when the USB does not supply a
replacement.  The hooked boot image is not rewritten when `prog1` is already
hooked.

## 7. Uninstalling

1. Boot the USB menu and open **MANAGE INSTALLATION**.
2. Select **UNINSTALL OPENENTUNE** (available when `prog1` is hooked or
   `/fs/sd0/p6/openentune` exists).
3. Review the warning: uninstall removes the payload, configuration, and
   CarPlay pairing state.  If `prog1` is hooked, it restores stock `prog1`
   from an unhooked `prog2`.
4. Confirm and keep USB connected until complete.  Uninstall aborts without
   changes if no valid stock `prog2` image is available.

## 8. Recovery

- **Install or boot-slot error:** check the on-screen message, USB
  `logs/maintenance.log`, `/tmp/entune-maint.log`, and
  `/tmp/entune-bootslot*.log`.
- **Hooked `prog1` does not boot:** the stock fallback slot remains available
  from the Boot Slot Manager; or over UART/SSH use:

  ```sh
  /fs/sd0/p6/openentune/entune-bootslot status
  /fs/sd0/p6/openentune/entune-bootslot set prog2
  /fs/sd0/p6/openentune/entune-bootslot wait-commit
  ```

- Do not manually modify `/prog2/secondary.ifs`; keep a stock fallback.
- Never run `pidin fds` on the unit (hardware watchdog trap).  See
  [deployment.md](deployment.md) for full recovery and [building.md](building.md)
  for building from source.

## Release files

- [`openentune-entune-2.0-usb-v0.1.4.img.bmap.zip`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.img.bmap.zip)
  — ready-to-flash 8 GB+ USB image for balenaEtcher (**download first, then
  Flash from file**), including `.meta/image.bmap` and `.meta/manifest.json`
  for block-map sparse writing and verification.  This is the primary release
  artifact.
- [`openentune-entune-2.0-usb-v0.1.4.files.tar.gz`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.files.tar.gz)
  — ready-to-copy USB tree for the alternative manual FAT32 method.

The two artifact SHA-256 checksums are listed in
[release-notes-v0.1.4.md](release-notes-v0.1.4.md).  A separate payload tarball
or separate checksum asset is not published for v0.1.4; the USB artifacts
contain the payload and installer.
