# Root access, installation, deployment, and recovery

This document is for the verified **Entune 2.0 Panasonic 13.5CY DRA74x**
target `13TDANNA-DA11`.  The other confirmed US/Mexico DRA74x model IDs in
[entune-2.0-models.md](entune-2.0-models.md) are untested with OpenEntune;
other Entune generations are unsupported.  Review
[hardware.md](hardware.md) and [entune-2.0.md](entune-2.0.md) first.

## 1. Root access

### UART root console

The stock QNX console on UART `/dev/ser3` (115200 8N1) provides a root shell
(uid 0) once boot reaches the shell prompt.  No login prompt is required on
that console.  This is the primary recovery and bring-up access path.

Use the physical UART connection described in
[hardware.md](hardware.md#uart-console) — the physical connector location and
pinout are a **placeholder** awaiting user input.  Send a newline to get a
prompt; connect through `tools/uart_exec.py` once your host serial bridge is
configured.

### SSH root access

OpenEntune includes Dropbear built from `targets/entune-2.0/dropbear/` and a
boot payload script `targets/entune-2.0/payload/start_ssh.sh`.  When started:

* It brings up the ASIX USB Ethernet adapter as `en0` at **`10.1.1.47/24`**.
* It installs `dropbear`, `dbclient`, `dropbearkey`, `scp`, and `ssh`
  symlinks in `/tmp` pointing to `dropbearmulti`.
* It ensures `/dev/urandom` exists and is seeded/readable
  (`/fs/sd0/random -p -t`, waiting for the device to return bytes) and
  starts `devc-pty` if needed.
* It persists the Ed25519 host key at
  `/map/ssh/dropbear_ed25519_host_key` when `/map/ssh` exists, so the host
  fingerprint is stable across reboots.
* It starts Dropbear in passwordless root mode:

  ```sh
  /tmp/dropbear -B -p 22 -r "$HOST_KEY"
  ```

Log in from the host with a standard OpenSSH client (no key file is bundled
or required):

```sh
ssh -p 22 root@10.1.1.47
```

No `authorized_keys` file is installed or copied.  This passwordless root SSH
service is intended only for trusted/isolated networks; do not expose it to
untrusted networks.

`start_ssh.sh` also stops the noisy `dumper` process (`slay -f dumper`).  On
the stock unit, `dumper` is the Panasonic crash handler that can trigger a
hardware reset when a process crashes.  Stopping it avoids surprise reboots
while developing, at the cost of losing stock crash-dump handling until the
next boot.

### Starting SSH manually over UART

If the persistent hook/payload is not installed yet and the binaries are
staged under `/map`:

```sh
# On the target over UART:
sh /map/ssh/start_ssh.sh &
```

If `dropbearmulti` is on the persistent payload, `/map`, or a USB stick, the
script also looks under `/fs/sd0/p6/openentune`, `/fs/sd0/p6/openentune/ssh`,
`/fs/U0`, and `/fs/U0/ssh`.  Remember `/fs/U0` disappears when the stick is
unplugged.

## 2. Build and stage artifacts

Build the full stack per [building.md](building.md).  The payload packaging
step produces `$OPENENTUNE_BUILD/payload/`:

* `payload/openentune/` — install at `/fs/sd0/p6/openentune/`.
* `payload/map/` — stage at `/map/`.
* `$OPENENTUNE_BUILD/secondary.ifs.hook` — hooked IFS for `/prog1`.

Both `openentune` and `map` trees contain:

```
boot.sh
openentuned
aa-app
cp-app
touch_diag
entune-bootslot
ssh/start_ssh.sh
ssh/dropbearmulti
```

### Transferring files

Use one of:

* **SSH `scp -O`** (legacy SCP protocol; the target Dropbear has no SFTP
  server):

  ```sh
  scp -O -r -i ~/.ssh/your_key payload/map/. root@10.1.1.47:/map/
  ```

* **UART + `b64recv`** (build `tools/build-tools.sh`; see
  [tools/README.md](../tools/README.md)):

  ```sh
  tools/uart_exec.py --timeout 60 \
      "/map/b64recv /map/aa-app.new 755" < build/aa-app/aa-app.stripped
  ```

  Stage `b64recv` on `/map/b64recv` first for a new unit.

**Never overwrite a running executable in place.**  On FAT32 and while a binary
is executing, transfer to a temporary name and then `mv`:

```sh
tools/uart_exec.py --timeout 60 "/map/b64recv /map/aa-app.new 755" \
    < build/aa-app/aa-app.stripped
tools/uart_exec.py --timeout 5 "mv /map/aa-app.new /map/aa-app"
```

Stop `openentuned` (and its child `aa-app`) with `slay -f openentuned` before
replacing the platform daemon or app if needed.  Do not kill or restart
`vehicle.exe` or `kingdom.exe`.

## 3. Temporarily stage on `/map` (safe bring-up)

`/map` is the persistent internal eMMC FAT32 partition (~7.4 GB).  The payload
scripts prefer `/fs/sd0/p6/openentune/`, then fall back to `/map`:

* `boot.sh` looks for `/fs/sd0/p6/openentune/openentuned`, then
  `/map/openentuned`.
* `openentuned` looks for `/fs/sd0/p6/openentune/aa-app`, then `/map/aa-app`,
  for `/fs/sd0/p6/openentune/cp-app`, then `/map/cp-app`, and for
  `/fs/sd0/p6/openentune/touch_diag`, then `/map/touch_diag` (overridable with
  `OPENENTUNE_AA_APP`, `OPENENTUNE_CP_APP`, and `OPENENTUNE_TOUCH_DIAG`).
* `boot.sh` looks for `/fs/sd0/p6/openentune/ssh/start_ssh.sh`, then
  `/map/ssh/start_ssh.sh`.
* `start_ssh.sh` prefers `dropbearmulti` next to the script itself, then
  falls back to `/fs/sd0/p6/openentune/ssh`,
  `/fs/sd0/p6/openentune`, `/map/ssh`, `/map`, `/fs/U0/ssh`, or `/fs/U0`.

So you can test the entire payload on `/map` without modifying the boot image:

1. Stage `payload/map/.` to `/map/` (via SSH `scp -O` or UART).
2. Ensure `/map/ssh/start_ssh.sh` and `/map/boot.sh` are executable.
3. Start it over UART:

   ```sh
   sh /map/ssh/start_ssh.sh &
   /map/openentuned &
   ```

   or run `/map/boot.sh &` to start both the same way the boot hook does.
   The daemon launches `/map/aa-app` when a phone is selected.

This path is easy to recover: files live on `/map`, and a unit reboot with no
persistent hook simply returns to the stock boot flow.

## 4. Stock-unit USB menu and backup (`HfofshbSnnk.ti`)

This path runs from a FAT32 USB flash drive and can either run OpenEntune
directly from USB or install/update the persistent payload and hooked boot
image through **MANAGE INSTALLATION**.  It works on a stock `/prog2` unit or
a `/prog1` unit without the persistent hook.

Build the USB tree:

```sh
source scripts/env.sh
scripts/gen-screen-stub.sh "$OPENENTUNE_LIBSCREEN"   # once
scripts/build-tools.sh
DROPBEAR=$OPENENTUNE_BUILD/dropbear/dropbearmulti \
    scripts/package-usb.sh
```

Copy the contents of `$OPENENTUNE_BUILD/usb-stick/` (or extract
`$OPENENTUNE_BUILD/openentune-entune-2.0-usb.tar.gz`) to the root of a FAT32
USB flash drive and make sure the scripts/binaries keep executable
permissions if your host/mount honours them:

```
HfofshbSnnk.ti
USB-README.txt
entune-menu
backup.sh
openentuned
aa-app
cp-app
touch_diag
entune-bootslot
ssh/start_ssh.sh
ssh/dropbearmulti
LICENSE
NOTICE.md
licenses/
```

Insert the drive into the head unit and boot it.  Stock `start.sh` waits
about 30 seconds and then checks `/fs/U0/HfofshbSnnk.ti`; it runs
`decode ... /tmp/GenericTool.sh` and executes the decoded launcher, which
stops the stock crash `dumper` and starts `/fs/U0/entune-menu`.  The menu
appears over the stock HMI (800x480 Screen z-order `3000000`) and takes over
panel touch via ACUA pno `0x7f05`; native touch is restored on exit or
`SIGTERM`.  It registers no key listener.

Menu actions:

* **BACKUP UNIT** — runs `/fs/U0/backup.sh` with the same output layout as
  `Android-Auto-on-Entune-13.5CY/tools/start.sh`:
  `/fs/U0/<Platform>_<serial>/` (`ident.txt`, logs, `ramfs.cpio`,
  `qspi_nor.dump`, `sd0.dump`, `pidin_runtime.log`, `done`).  It also saves
  both boot-slot images and manifests under `slots/prog1/` and
  `slots/prog2/` (`secondary.ifs` + `info.txt` with size and CRC32), and
  writes `slot_backup.log` plus maintenance log entries.  The menu shows
  staged progress and elapsed time, refuses to overwrite a folder that
  already has a non-empty `done`, and offers **SHUTDOWN UNIT** or **BACK
  TO MENU** on completion.  The script omits the unsafe `pidin fds` probe
  (hardware watchdog trap) and does not unmount/shutdown itself; the menu
  performs a clean sync + shutdown only when requested.  Expect about 15
  minutes and ~4 GB of free space on the drive; do not unplug it mid-backup.
* **RUN OPENENTUNE FROM USB** — closes the menu/restores native touch, starts
  SSH from `/fs/U0/ssh/start_ssh.sh`, then launches `/fs/U0/openentuned` with
  `OPENENTUNE_AA_APP`, `OPENENTUNE_CP_APP`, `OPENENTUNE_TOUCH_DIAG`, and
  `OPENENTUNE_CONFIG` pointing at the USB drive.  The stock UI returns until
  a phone connects; logs are `/tmp/openentuned.log` and `/tmp/start_ssh.log`.
  If an `openentuned` is already running, the menu refuses to start another.
  Menu child processes must not call `setsid()`: on QNX 6.5 that tears down
  the shared session's `ArtMsg_Server`/ACUA services, so `openentuned` loses
  node registration and stock input processes exit.  Children also close
  inherited menu FDs before `exec` so they do not keep Screen/ACUA connections
  open.
* **SYSTEM INFO** — two pages: **STATUS** shows live per-core and overall CPU
  usage, memory used/free/total, active/next boot slot and counter, and all
  mounted persistent writable filesystems with used/free space (volatile
  tmpfs/RAM mounts and read-only mounts are omitted); **IDENTITY** shows the
  SPID fields, firmware versions (`13cymain_version.dat`, `j5_version.dat`,
  `USRCONF` `NAV_APL_VERSION`) and `uname()` values matching `ident.txt`.
* **MANAGE INSTALLATION** — opens a page showing the p6 payload state,
  `prog1`/`prog2` hook state, ACTIVE/NEXT/COUNTER, and USB payload readiness.
  Actions are **INSTALL / UPDATE** and **UNINSTALL**.
  - **INSTALL / UPDATE** requires a complete USB payload.  If `prog1` is
    already hooked, it installs/updates only the p6 payload (preserving
    `carplay/` and existing config when the USB does not supply
    replacements) and sets next boot to `prog1`.  If `prog1` is not hooked, it
    requires `prog1` and `prog2` to be identical; when active on `prog1` it
    switches next boot to `prog2` and reboots so install can be restarted from
    `prog2`; when active on `prog2` it builds hooked `prog1` from the unit's
    stock image, writes it atomically, installs/updates payload, and sets next
    boot to `prog1`.  Boot-image patching walks the QNX IFS directory to find
    `fs/sd0/start.sh`, inserts the hook, trims comments/blank lines as needed
    to fit, pads to the original slot size, and recomputes the IFS checksum.
    Compressed/unsupported IFS images abort.  Free space on `/` must be at
    least the current `/prog1/secondary.ifs` size.  The free-space check runs
    first; if it fails, the menu verifies both slots are identical stock
    images, and when `/fs/sd0/VUPDATA_RESUME.BIN` is present it offers to
    delete that file and automatically retry the install after confirmation.
    The file is never deleted without the user's confirmation.  Success offers
    a confirmed **REBOOT UNIT** button.
  - **UNINSTALL** is enabled when `prog1` is hooked or p6 payload exists.  It
    removes `/fs/sd0/p6/openentune` (including config and CarPlay
    pairing state), and when `prog1` is hooked restores stock `prog1` from an
    unhooked `prog2`.  It aborts without changes if no stock `prog2` image is
    available.  The boot record is left unchanged.  Both install/update and
    uninstall require the USB backup/log folder and log BEGIN/RESULT lines to
    `logs/maintenance.log`.
* **BOOT SLOT** — shows ACTIVE, NEXT and COUNTER and provides TOGGLE NEXT,
  BACK UP PROG1/PROG2, and RESTORE PASSIVE SLOT.  Every action requires a
  writable USB backup folder and runs in the background with progress and a
  BEGIN/RESULT entry in `logs/maintenance.log`.  Restore accepts either
  slot's backup, checks size/CRC32 and root free space, stages to a temporary
  file on the same filesystem, verifies it, and replaces only the passive
  slot.  The active slot is never written and the boot record is not changed
  by restore.
* **REBOOT UNIT** — asks for confirmation, restores native touch/closes the
  menu, then runs `sync` + `/proc/boot/shutdown` to restart the unit.
* **EXIT TO STOCK UI** — restores native touch and closes the overlay.

When `openentuned` starts from the persistent p6 payload and remains
healthy for 3 minutes, it runs `entune-bootslot auto-maintain` in the
background.  This resets the boot counter only when `ACTIVE == NEXT`, no VUP
install status is set, and the counter is at least `7`; it never changes a
pending slot switch.  Output is in `/tmp/openentuned-bootslot.log`.

The double-APPS OpenEntune selector has the same two-page **SYSTEM INFO**
screen, a **BOOT SLOT** manager with the same helper-backed actions, and a
**REBOOT UNIT** entry (with its own confirmation screen); confirmed reboot
puts `openentuned` through its normal shutdown path before invoking
`/proc/boot/shutdown`.  Uninstall is intentionally USB-menu-only because
`openentuned` runs from the payload it would remove.  Boot-slot operations
are blocked while a maintenance worker is running; double-APPS/HOME cannot
dismiss the selector during an operation.

If the menu is interrupted abnormally, rerun it (restores the previous
snapshot before taking over again) or run `/fs/U0/entune-menu --restore` from
UART to put back missing native touch entries from
`/tmp/entune_menu_touch.bak`.  Menu logs are `/tmp/entune-menu.log`,
`/tmp/entune-backup.log`, `/tmp/entune-backup.status`,
`/tmp/entune-maint.log`, `/tmp/entune-maint.status`, and
`/tmp/start_ssh.log`.  Persistent boot-slot/uninstall begin/result entries are
appended to `/fs/U0/<Platform>_<serial>/logs/maintenance.log` with active/next/
counter, source/destination paths, checksums and errors for UART recovery.

## 5. Persistent installation

Persistent installation has two independent pieces:

1. **Persistent payload** on internal eMMC `/fs/sd0/p6/openentune/`.
2. **Boot hook** in `/prog1/secondary.ifs` that runs
   `/fs/sd0/p6/openentune/boot.sh &` during stock boot.

### 5.1 Install the payload on `/fs/sd0/p6/openentune/`

Create `/fs/sd0/p6/openentune/` (and `openentune/ssh/`) if needed, then copy
`payload/openentune/` there.  Keep the same permissions (`755` for scripts and
`dropbearmulti`).  The files are:

```
/fs/sd0/p6/openentune/boot.sh
/fs/sd0/p6/openentune/aa-app
/fs/sd0/p6/openentune/cp-app
/fs/sd0/p6/openentune/touch_diag
/fs/sd0/p6/openentune/entune-bootslot
/fs/sd0/p6/openentune/ssh/start_ssh.sh
/fs/sd0/p6/openentune/ssh/dropbearmulti
```

`boot.sh` starts (or checks) `/fs/sd0/random -p -t` and waits until
`/dev/urandom` is seeded/readable before backgrounding `start_ssh.sh` (first
match wins) and `openentuned` (which launches the projection apps).  Logs
default to stdout/stderr, so the daemon's output follows the stock boot
console and only warnings/errors are shown by default.  Set
`OPENENTUNE_LOG_LEVEL=info` (or `verbose`) for more detail,
`OPENENTUNE_LOG_FILE=<path>` to append to a file, or `OPENENTUNE_VERBOSE=1`
as shorthand for verbose diagnostics.  Keeping the payload in
`p6/openentune` survives reboots and USB stick removal.

`/fs/sd0/p6/openentune/openentune.conf` stores the menu settings (currently
`parked_mode=0|1`, created on the first toggle; default off).  It is not part
of the packaged payload, so binary updates leave the user's choice intact.
Set `OPENENTUNE_CONFIG=<path>` to override it for testing.

**Do not install custom files on `p3`.**  Do not modify unrelated `/fs/sd0`
stock files (`USRCONF`, `start.sh`, `SPID_*`, etc.).

### 5.2 Build and flash the boot hook

`scripts/build-ifs.sh` takes the stock `secondary.ifs` and produces
`build/secondary.ifs.hook` (SHA-256 verified for the known Entune 2.0 stock
image; see [building.md](building.md#scriptsbuild-ifssh)).  The hook inserts
this block into `fs/sd0/start.sh` before the USB `HfofshbSnnk.ti` block:

```sh
# Persistent custom hook: run internal p6 payload if present.
if test -f /fs/sd0/p6/openentune/boot.sh ;then
	sh /fs/sd0/p6/openentune/boot.sh &
fi
```

The stock boot flow continues unchanged when the payload is absent.

**Manual flashing: write only to `/prog1/secondary.ifs`, the active slot.  Keep
`/prog2/secondary.ifs` stock as the fallback.  Never patch both slots.**
The menu's Boot Slot Manager can explicitly restore a chosen backup to the
passive slot; when the unit is booted from `/prog1` that replaces the
`/prog2` fallback, so only do it with a verified backup and a clear
confirmation.

Before writing, verify:

* The image you built is from the correct stock `secondary.ifs` for your unit
  and firmware version.
* The SHA-256 of your generated image matches the expected output (for the
  verified stock image:
  `6b7e245105da0d05ab8a738ee743cc36f30e12a3256c7b27d43390b6bbe39356`).
* You have a copy of the stock image safely stored on `/map` or your host.

Transfer the hooked image (it is ~160 MB; UART is slow, so use SSH `scp -O`
when available or plan a long UART transfer with `--timeout` sized
appropriately) to a temporary file such as `/map/secondary.ifs.hook`.  Then,
with explicit intent, copy it to the active slot using a temporary file and
rename where the target filesystem permits, or a properly sized `dd`:

```sh
# Example target-side command; run only after verifying the source image.
cp /map/secondary.ifs.hook /prog1/secondary.ifs.new
mv /prog1/secondary.ifs.new /prog1/secondary.ifs
```

Check the written image with `md5sum`/`cksum` or by pulling it back if your
target tools permit; do not modify `/prog2`.  File system and boot-slot update
details are firmware-version dependent; confirm the active slot before
writing.

### 5.3 Boot-slot rules

* Active slot: `/prog1/secondary.ifs` — hooked image.
* Fallback slot: `/prog2/secondary.ifs` — stock image, never patched.
* Only one slot is ever modified.  If the active image fails and the unit
  falls back to `/prog2`, you still have the stock boot flow and can reflash
  or recover over UART.

## 6. Recovery

### App or SSH failure

* Log in over UART (or SSH if it is still up) and inspect the console log.
* Restart the app/SSH manually from `/map` or `/fs/sd0/p6/openentune`.
* If the payload on `p6/openentune` is bad, move/test a known-good payload on
  `/map` (or remove/rename `/fs/sd0/p6/openentune/boot.sh`) so the hook does
  nothing on the next boot.  The stock boot flow still runs when the hook
  finds no `boot.sh`.
* If the hooked `/prog1` image fails to boot, rely on the stock `/prog2`
  fallback.  Do not modify `/prog2`.

### Touch listener recovery

`openentuned` snapshots the native `vehicle.exe` touch listeners to
`/tmp/touch_regs.bak` before taking over touch and restores them on clean exit
or when the projection app disconnects/crashes.  If the daemon is killed,
native touch may stay unregistered until restored.  Use the diagnostic:

```sh
touch_diag --restore      # restore missing touch listeners from snapshot
touch_diag --regtest      # verify snapshot/unregister/restore path
```

`touch_diag` is built into `$OPENENTUNE_BUILD/tools/touch_diag`.  Stage it on
`/map` as needed.  Never attempt to fix this by killing/restarting
`vehicle.exe` or by touching `/dev/i2c4`.  Key listeners cannot be
unregistered; the app and diagnostic detect and reuse existing entries.  See
[tools/README.md](../tools/README.md) for all options and ACUA cautions.

### Stale Android Auto accessory mode

If a phone was interrupted during AOAP negotiation and stays stuck in
accessory mode (`18d1:2d00` or `18d1:2d01`) and does not re-enumerate, reset
stale accessory devices with:

```sh
aa-app reset
```

This resets matching accessory USB devices and returns; see
[android-auto.md](android-auto.md).

### Audio/touch/display recovery checklist

* Touch not working: set `OPENENTUNE_LOG_LEVEL=info` (or `verbose`) and check
  the `openentuned`/`aa-app` log for takeover/restore and pno errors; run
  `touch_diag --restore`; verify no stale `0x7f03` entries were poisoned by
  key use (use `0x7f02` for keys, `0x7f03` for projection touch).
* No audio: default AA playback must be card 1/dev 1; check log for
  `AA_AUDIO_DEVICE` overrides and ALSA open errors.  Card 0/dev 1 is RX-only
  mic/reference and cannot clock playback.
* No microphone: default is Sound.exe VoiceIn/ECNR on the ACUA pno; fallback
  is ALSA `pcmC0D0c` (card 0/dev 0).  Check `AA_MIC_*` overrides and whether
  the Sound service is available.
* No video: check H.264 packets/log, Screen stub linkage (`libscreen.so.1` is
  provided by the target at runtime), and whether `/map/video.h264` capture
  works with `AA_CAPTURE=1`.

## 7. Firmware updates

Prefer updating stock firmware **before** installing OpenEntune.  For the
Panasonic 13.5CY Entune 2.0 family, the latest known official firmware set is
**T-SB-0045-22 Rev1** (June 2022); no newer Entune 2.0 firmware update bulletin
has been identified, and Toyota retired Entune App Suite services in October
2023.  See
[install.md](install.md#before-you-begin-update-stock-firmware-first) for the
pre-install update guidance and backup order.

**Firmware update slot swapping is intentionally not reverse-engineered.**
OpenEntune does not implement or automate manufacturer firmware updates and
does not know how a given stock update selects or swaps `/prog1`/`prog2`.

Consequences:

* A stock/factory firmware update may overwrite `/prog1/secondary.ifs`,
  remove the persistent boot hook, or change boot slots.
* After any firmware update, do not assume the hook survived.  Verify the
  unit boots normally first, preserve a copy of the new stock image, and only
  then rebuild and re-apply the hook if the patch applies cleanly to that
  version.
* Never manually patch both `/prog1` and `/prog2`; keep a stock fallback slot
  at all times.  A deliberate Boot Slot Manager restore to the passive slot
  replaces that fallback when booted from `/prog1`, so keep a verified backup.
* Keep the persistent payload in `/fs/sd0/p6/openentune/`; a stock update may
  leave `p6` intact or may not — keep a copy of your payload/keys on `/map` or
  your host.
