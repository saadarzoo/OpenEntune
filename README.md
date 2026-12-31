# OpenEntune

OpenEntune is an open application platform for Toyota Entune head units running
QNX Neutrino.  It provides shared, target-specific platform services (display,
video overlay, ALSA audio, microphone capture, ACUA touch/button input,
persistent storage, and optional SSH diagnostics) plus a common framework so
multiple projection and native apps can run on the same unit.

The platform daemon (`openentuned`) owns ACUA touch/keys, focus/selector,
QNX Screen video decode/presentation, ALSA playback, Sound.exe microphone
capture, and USB phone arbitration.  The first app is **Android Auto**
(`aa-app`, native ARMv7 C++ over USB/AOAP using aasdk, mbedTLS, protobuf, and
the shared platform services).  **CarPlay** (`cp-app`, separate GPLv3
component) is wired and bench-verified on an iPhone XS (iOS 18.7.13): the raw
USB `0x52` switch, CDC-NCM/lwIP link, lockdown pairing/TLS, MFi iAP2
authentication, AirPlay video and aligned 800x480 touch work, including
unplug/replug recovery, APPS selector and HOME native/projected focus toggle.
Real amplifier/speaker and microphone/ECNR hardware validation, iOS 19+ testing,
and broader Android Auto boot-time auto-connect testing remain.  A
backup-camera app remains a placeholder only.

## First release

**v0.1.4** is the current Entune 2.0 pre-release.  For end users:

- [Installation guide](docs/install.md)
- [v0.1.4 release notes](docs/release-notes-v0.1.4.md)
- [Entune 2.0 DRA74x model ID list](docs/entune-2.0-models.md)

The v0.1.4 pre-release provides two USB artifacts:

- [`openentune-entune-2.0-usb-v0.1.4.img.bmap.zip`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.img.bmap.zip)
  — balenaEtcher extended image with `.meta/image.bmap` and `.meta/manifest.json`
- [`openentune-entune-2.0-usb-v0.1.4.files.tar.gz`](https://github.com/ColtB45/OpenEntune/releases/download/v0.1.4/openentune-entune-2.0-usb-v0.1.4.files.tar.gz)
  — manual FAT32 copy alternative

Download the `.img.bmap.zip`, then in balenaEtcher choose **Flash from file**
and select it.  Do not use **Flash from URL**, because it does not use the bmap
sparse mode.  The v0.1.3, v0.1.2 and v0.1.1 releases and tags remain for
source/history, but their USB image assets have been withdrawn; v0.1.4
supersedes them and includes the required root-level `boot.sh`, firmware 0167
fixes, input/HOME handoff fixes, the projection-window visibility latency fix,
the prog1 install free-space recovery flow, and the boot-slot QSPI
commit/USB-logging fix.  The historical v0.1.0 tag remains available for
source history.
No manual FAT32 formatting, extraction, or file copying is needed when using
the image.  Source tags and build instructions remain in
[docs/building.md](docs/building.md).

## Screenshots

Screenshots and hardware setup from the verified Entune 2.0 unit (Panasonic 13.5CY, `13TDANNA-DA11`):

<table>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/android-auto-launcher.jpg" alt="Android Auto app launcher showing the app grid" width="100%"><br>
      <strong>Android Auto app launcher</strong>
    </td>
    <td width="50%" align="center">
      <img src="docs/images/selector-carplay-active.jpg" alt="OpenEntune APPS selector with CP-APP active" width="100%"><br>
      <strong>APPS selector — CarPlay active</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/carplay-home.jpg" alt="Apple CarPlay home screen" width="100%"><br>
      <strong>Apple CarPlay home screen</strong>
    </td>
    <td width="50%" align="center">
      <img src="docs/images/carplay-maps.jpg" alt="Apple CarPlay Maps" width="100%"><br>
      <strong>Apple CarPlay Maps</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/touch-diagnostics.jpg" alt="Touch diagnostics screen with live coordinates and touch trace" width="100%"><br>
      <strong>Touch diagnostics</strong>
    </td>
    <td width="50%" align="center">
      <img src="docs/images/system-info-live-status.jpg" alt="System Info screen showing live CPU, memory, and storage status" width="100%"><br>
      <strong>System Info — live CPU, memory, and storage</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/selector-android-auto-active.jpg" alt="OpenEntune APPS selector with ANDROID-AUTO active" width="100%"><br>
      <strong>APPS selector — Android Auto active</strong>
    </td>
    <td width="50%" align="center">
      <img src="docs/images/android-auto-maps.jpg" alt="Google Maps navigation in Android Auto" width="100%"><br>
      <strong>Android Auto Google Maps</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/android-auto-youtube.jpg" alt="YouTube home feed in Android Auto" width="100%"><br>
      <strong>YouTube in Android Auto</strong>
    </td>
    <td width="50%">
      <img src="docs/images/disassembled-head-unit.jpg" alt="Disassembled Entune 2.0 head unit on the test bench" width="100%"><br>
      <strong>Bench unit</strong>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/images/uart-raspberry-pi.jpg" alt="UART connections between the head unit and a Raspberry Pi" width="100%"><br>
      <strong>UART connection to the Raspberry Pi</strong></td>
    <td width="50%" align="center"></td>
  </tr>
</table>

## Videos

OpenEntune demo clips from the verified Entune 2.0 unit:

https://github.com/user-attachments/assets/b865b920-b692-444b-8e33-eabf18f3538f

**OpenEntune installer boot from the USB menu**

https://github.com/user-attachments/assets/7a4b94cc-ebc9-4209-bebc-c3dd58bab224

**Android Auto startup with an early OpenEntune build**

## Support status

| Target / feature | Status |
| :--- | :--- |
| **Entune 2.0** — Panasonic 13.5CY DRA74x family (verified on `13TDANNA-DA11`, Toyota `86100-35412`, CQ-XT15EAAJ) | **Verified on DA11; other model IDs untested** |
| Android Auto (`aa-app`) | **Working / verified / needs testing** |
| Apple CarPlay (`cp-app`) | **Working / bench-verified / needs testing** |
| Other Entune generations | **Unsupported / not implemented** |
| Backup camera app | **Not implemented** (placeholder directory only) |

**Needs testing:**
- **Other Entune 2.0 model IDs:** `13TDANNA-DA11` is the only unit verified with OpenEntune. The other confirmed US/Mexico DRA74x model IDs in [docs/entune-2.0-models.md](docs/entune-2.0-models.md) belong to the same Entune 2.0 13.5CY family but are untested.
- **Android Auto:** boot-time auto-connect needs broader testing. Some phones (Pixel 8 Pro on Android 17) do not auto-connect after a unit reboot and must be unplugged/replugged.
- **CarPlay:** all testing has been with an iPhone XS on iOS 18; iOS 19+ needs testing.
- **Both:** real amplifier/speaker and microphone/ECNR hardware validation.

Only the verified 13.5CY DRA74x `13TDANNA-DA11` target is validated.  The
other Entune 2.0 model IDs in [docs/entune-2.0-models.md](docs/entune-2.0-models.md)
are untested; do not assume APIs, filesystem layout, boot images, audio
routing, or input paths are identical without verifying them.  Do not apply
this repository to other Entune generations.

## Repository layout

```
apps/
  android-auto/         Working Android Auto head-unit app (sources + README)
  carplay/              cp-app (GPLv3 wired CarPlay client + bench probes)
  backup-camera/        Placeholder; no backup-camera implementation
framework/              Shared app/platform contracts and platform IPC client
targets/
  entune-2.0/           Entune 2.0 platform daemon (openentuned), ACUA support,
                        Screen shim, Dropbear config, payload scripts, patches
libs/
  aasdk-port/           mbedTLS-backed aasdk SSL wrapper and QNX random source
  libusb-shim/          libusb-1.0 API over QNX io-usb/libusbdi
  libavc-compat/        QNX libc compatibility for AOSP libavc
  patches/              Maintained upstream and target patches
tools/                  Curated UART/file-transfer tools, touch diagnostic, and USB stock-unit menu
scripts/                Dependency fetch, cross-build, IFS, and payload scripts
docs/                   Hardware, build, deployment, target, and framework docs
```

Proprietary firmware, dumps, vendor libraries, and binaries (`libacua.so`,
`libcpp.so*`, `libscreen.so.1`, `HfofshbSnnk.ti`, etc.) are **not** included.
See [docs/building.md](docs/building.md) for how to obtain or extract the
external inputs each build step needs from your own unit or firmware image.

## Quick start

1. Before installing, update the Entune unit to the latest available official
   Toyota stock firmware for its exact model ID, confirm it boots normally,
   then follow [docs/install.md](docs/install.md) to back up and install the
   prebuilt release.
2. Read [docs/hardware.md](docs/hardware.md) and
   [docs/entune-2.0.md](docs/entune-2.0.md) before touching a unit.
3. To build from source, set up the QNX 6.5 ARMv7 toolchain and run the build:
   [docs/building.md](docs/building.md).
4. For manual/advanced deployment and recovery:
   [docs/deployment.md](docs/deployment.md).
5. Review the Android Auto app and its runtime switches:
   [docs/android-auto.md](docs/android-auto.md).
6. For platform concepts and writing a new app:
   [docs/framework.md](docs/framework.md).

Minimal build command (after installing the toolchain and supplying the
required target inputs `libscreen.so.1` and stock `secondary.ifs`):

```sh
cd OpenEntune
source scripts/env.sh
export OPENENTUNE_LIBSCREEN=/path/to/target/libscreen.so.1
export STOCK_IFS=/path/to/stock-secondary.ifs
scripts/build-all.sh
```

The resulting binaries, payload tree, and hooked IFS image are written under
`$OPENENTUNE_BUILD` (default `build/`, gitignored).

## Safety summary

* On Entune 2.0, only `/prog1/secondary.ifs` is ever hooked manually.  Keep
  `/prog2/secondary.ifs` stock as the fallback and **never patch both slots**.
  The Boot Slot Manager can explicitly restore a chosen backup to the passive
  slot (which replaces `/prog2` when booted from `/prog1`).
* Persistent custom files belong in `/fs/sd0/p6/openentune/`.  Do not store custom
  files on `p3`, and do not touch stock `/fs/sd0` configuration files.
* Never run `pidin fds` on the target and never touch `/dev/i2c4`.
  See [docs/entune-2.0.md](docs/entune-2.0.md) for the full list of hardware
  and resource-manager traps.
* Update stock firmware **before** installing OpenEntune.  For the Panasonic
  13.5CY Entune 2.0 family, the final known firmware set is T-SB-0045-22 Rev1
  (June 2022), and Toyota retired Entune App Suite services in October 2023.
  See [docs/install.md](docs/install.md#before-you-begin-update-stock-firmware-first).
* Firmware update slot swapping is intentionally not reverse-engineered.  A
  stock firmware update may replace the hooked IFS; re-apply only after
  verifying the new stock image.  See
  [docs/deployment.md](docs/deployment.md#firmware-updates).

## Legal

OpenEntune is licensed under the **GNU General Public License version 3 only**
(`GPL-3.0-only`); see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md) for
third-party component licenses.  Reverse engineering and integration here are
intended for interoperability and personal use on hardware you own.  Firmware
images, vendor binaries, extracted libraries, and dumps are not redistributed
by OpenEntune.

`apps/carplay/` (`cp-app`) is a separate **GPL-3.0-only** component; see
[apps/carplay/README.md](apps/carplay/README.md) and
[apps/carplay/NOTICE.md](apps/carplay/NOTICE.md).  Its PolyForm
Noncommercial-free dependency boundary is deliberate for future wireless work.

SSH is started in passwordless root mode by the bundled `start_ssh.sh`; use it
only on trusted/isolated networks.  No SSH key file is included or required.
