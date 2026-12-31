# Wired CarPlay with a newer iPhone, installed on the radio: step by step

This is the route that was followed on one truck.  At the end, CarPlay starts
from the radio itself: no USB stick and no hub, with the iPhone plugged into
the truck's own USB port.

| | |
|---|---|
| Vehicle | 2016 Toyota Tacoma, premium navigation, non-JBL |
| Radio | Panasonic Entune 2.0, Toyota `86100-04160`, model ID `13TDANNA-DA11`, faceplate ID `510103` |
| Stock firmware | 0167 (the final Toyota release for this model) |
| Phone | iPhone 17 Pro Max, iOS 27.3.1 |
| OpenEntune | v0.1.4, with the `cp-app` from this fork |

It has been done on this one radio only.  Steps 6 to 8 write to the radio.
Read [install.md](install.md) first: its safety notes apply here as well.

## What you need

- A USB flash drive, 8 GB or larger
- A USB hub, and a way to power it (for the test in step 5 on a truck with
  one USB port)
- The iPhone's cable
- A computer, to prepare the drive

## 1. Update the radio's stock firmware

Bring the radio to the latest official Toyota firmware for its exact model ID
before anything else, through Toyota, a dealer or TIS.  Let the update finish
and check that the radio works normally afterwards.

On this model the last two digits of the "Audio" version on the radio's
Software Update screen are the release number in hexadecimal: `A7` is 167.

## 2. Prepare the USB drive

Follow [install.md, section 1](install.md#1-prepare-the-usb-drive) with the
OpenEntune **v0.1.4** image and balenaEtcher.

## 3. Put this fork's `cp-app` on the drive

The `cp-app` in v0.1.4 does not get a session started with this iPhone.  The
one built from this fork does.

1. Open the fork's [Actions page](https://github.com/saadarzoo/OpenEntune/actions)
   and the latest successful run of **cp-app**.  You need to be signed in to
   GitHub to download from it.
2. Download the artifact and unzip it.
3. Copy `cp-app` from it to the root of the USB drive, replacing the one that
   is there.

To build it yourself instead, see `scripts/build-cp-app-only.sh`.

## 4. Start the USB menu and back up

1. Put the drive in the truck's USB port with the truck off.
2. Start the truck and wait.  The **OPENENTUNE USB** menu appears about 30
   seconds after the radio has started.  If it does not, turn the engine off,
   open the driver's door, wait 30 seconds and start again.
3. Choose **BACKUP UNIT** and let it finish (about 15 minutes).
4. Open **SYSTEM INFO** and note the active slot and the free space.
5. Turn the truck off, and copy the backup folder from the drive to your
   computer.

## 5. Try CarPlay from the drive

Nothing is written to the radio in this step.

1. Plug the hub into the truck's port, and the drive and the iPhone into the
   hub.  **Power the hub** from a 12 V charger: one truck port does not feed
   a hub, a drive and a phone.
2. Start the truck, and choose **RUN OPENENTUNE FROM USB** in the menu.
3. Unlock the iPhone and tap **Trust**, then allow CarPlay.
4. CarPlay appears on the radio's screen.

## 6. Sound

Press **MODE** on the wheel (or pick the source on the radio) until the radio
is on **Bluetooth audio**, with the iPhone paired to the truck's Bluetooth as
usual.  CarPlay stays on the screen.  Music, Siri, navigation prompts and
calls then use the truck's speakers and microphone, and the volume knob and
the wheel's track buttons work.

On this radio OpenEntune's own sound output is not heard yet, so Bluetooth is
the sound path.

## 7. Install on the radio

1. Start the USB menu again (drive in the truck's port, no hub needed).
2. Open **MANAGE INSTALLATION**.  It should show `PROG1: STOCK`,
   `PROG2: STOCK` and `USB PAYLOAD: READY`.
3. Choose **INSTALL / UPDATE** and confirm.  The bar can stay at 0 % for a
   few minutes.  Keep the engine running and the drive in.
4. At **INSTALL COMPLETE**, choose **REBOOT UNIT** and take the drive out.

The installer copies the `cp-app` that is on the drive, so the one from step
3 is what gets installed.

If the installer stops with **NOT ENOUGH ROOT SPACE FOR PROG1**, or because
the two slots differ, do step 8 and then come back here.

## 8. Only if the installer refused

This was needed on this radio: slot 1 still held the older firmware, and a
168 MB file left by the stock updater (`/fs/sd0/VUPDATA_RESUME.BIN`) took the
space the installer needs.

Do this only when the radio already shows the new firmware version and works
normally, so the stock update is known to be finished.

1. In the USB menu open **BOOT SLOT MANAGER**, and back up **PROG1** and **PROG2** to
   the drive.  Check in **SYSTEM INFO** that the active slot is **PROG2**.
2. Turn the truck off and copy the drive's backup folder to your computer.
3. Make the one-time cleanup launcher and put it on the drive in place of
   `HfofshbSnnk.ti` (keep the original file to put back later):

   ```sh
   python3 tools/entune_encode.py \
       targets/entune-2.0/payload/HfofshbSnnk.cleanup.ti.sh HfofshbSnnk.ti
   ```

   It copies `VUPDATA_RESUME.BIN` to the drive, checks that the copy has the
   same size, and only then deletes the file from the radio.  It deletes
   nothing while the stock updater's installer is running.  It writes
   `cleanup-log.txt` on the drive, then opens the menu as usual.
4. Start the truck with the drive in.  The menu takes a few minutes longer to
   appear this time.  **SYSTEM INFO** should now show about 220 MB free.
   If it still shows the old figure, restart the truck once more and look
   again: on this radio the space was not yet released right after the
   delete.
5. Open **BOOT SLOT MANAGER** → **RESTORE PASSIVE SLOT**.  The screen shows
   `ACTIVE: prog2  PASSIVE: prog1`.  Choose **PROG2 BACKUP** and wait for
   **PASSIVE SLOT RESTORED**.  Both slots now hold the same stock firmware.
6. Go to step 7.  Afterwards put the original `HfofshbSnnk.ti` back on the
   drive.

Do not switch the boot slot by hand at any point in this step.

## 9. Use it

1. Start the truck with no drive in.  The radio looks stock; OpenEntune
   starts in the background within about a minute.
2. Plug the iPhone into the truck's USB port and unlock it.
3. Switch the radio to **Bluetooth audio** with **MODE**.

Keep the USB drive as it is.  **MANAGE INSTALLATION → UNINSTALL** on it puts
slot 1 back to stock, and slot 2 is never changed by the installer.

## What works on this truck

- CarPlay picture, from the radio, with the phone on the truck's port
- Music, Siri, Apple Maps and calls through the truck's Bluetooth
- Volume knob, and next/previous track from the steering wheel
- Backup camera: shows in reverse, and CarPlay is back when in drive

## Known limits

- Sound goes over the truck's Bluetooth, not through CarPlay itself.
- A call that the iPhone places on its "CarPlay" audio route has no working
  microphone.  Pick the truck's Bluetooth as the audio route on the phone.
- No volume bar is drawn over CarPlay.
- CarPlay is not a source in the radio's own source list.

Details of every test are in
[CHANGELOG-community.md](../CHANGELOG-community.md).
