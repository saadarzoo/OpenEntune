# Community changelog: wired CarPlay on newer iPhones

**Status (2026-12-31): installed on the radio and in daily use. CarPlay starts from the unit itself with an
iPhone 17 Pro Max on iOS 27.3.1, with no USB stick and no hub: picture over USB, sound and microphone over the
unit's own Bluetooth. Built-in CarPlay sound is not solved yet.**

**OpenEntune v0.1.5 (2026-12-31) includes the iPhone fix (NCM notifications) and the pairing fallback for USB-only
runs, from [PR #6](https://github.com/ColtB45/OpenEntune/pull/6). Use v0.1.5 or newer; this fork's `cp-app` is no
longer needed for newer iPhones. v0.1.5 itself has not been run on this radio yet.**

**Step-by-step guide: [docs/guide-newer-iphones.md](docs/guide-newer-iphones.md).**
The CarPlay change alone, on top of v0.1.4, is in the branch
[`iphone-ncm-notify`](https://github.com/saadarzoo/OpenEntune/tree/iphone-ncm-notify).

## Installed on the radio (2026-12-31)

Radio 86100-04160, firmware 0167, OpenEntune v0.1.4 with this branch's `cp-app` (test build 3).

- The v0.1.4 installer could not run at first: slot 1 held the older stock firmware, slot 2 the new one, and
  ROOT had 61 MB free. A file left by the stock updater, `/fs/sd0/VUPDATA_RESUME.BIN` (168,557,821 bytes), took
  the space.
- Route that worked: back up both slots; copy that file to the USB drive and delete it from the unit
  (`HfofshbSnnk.cleanup.ti.sh`), 222 MB free afterwards (the launcher's own `df` right after the delete still
  showed 62,354 KB free, so the space was released later, not at once); **Restore Passive Slot** with the PROG2 backup, which
  made both slots identical stock; then **Install**, which completed.
- After a reboot with no USB drive, CarPlay comes up with the iPhone on the truck's own USB port.
- With the radio on Bluetooth audio: music from all speakers, Siri, Apple Maps, volume knob, and next/previous
  track from the steering wheel all work.
- Backup camera shows in reverse; CarPlay is back at once in drive.
- A call that the iPhone puts on its CarPlay audio route has no working microphone. With the phone's audio
  route on the truck's Bluetooth the call is normal.
- No volume bar over CarPlay. CarPlay is not a source in the radio's source list.
- Whether touch on the CarPlay screen works has still not been confirmed here.

A branch of [OpenEntune](https://github.com/ColtB45/OpenEntune) by ColtB45, starting from v0.1.3 (`d852810`).
v0.1.4 (`c8ce0d2`) was merged in on 2026-12-31; it changes no file this branch changes.
It is offered back to the project: take all of it, or any part. License unchanged, GPL-3.0-only. The CarPlay code
this changes comes from nbt_carplay by Valentin Radu; all existing notices stay as they are.

## Test build 3 (2026-12-30) - NOT YET TESTED ON A RADIO

- **Loudness in the log** (`util/Level.hpp`, audio and mic): the peak of what the iPhone sends and of what the
  microphone gives, or `(silent)`. Separates "no sound arrives" from "sound is lost after cp-app".
- **Run from memory** (`targets/entune-2.0/payload/HfofshbSnnk.ram.ti.sh`): a test launcher that copies the menu,
  openentuned and cp-app to `/tmp`, so the USB drive can be pulled and the iPhone gets the only port without a hub.
  The log is copied to the drive when it is plugged in again. Without aa-app; nothing is installed.
  **First try on the radio (2026-12-30): CarPlay did not come up in 3 starts and no log was saved. Cause unknown; do
  not use it yet.** The launcher itself ran up to its "started" line, which is after the copying.

### Sound test 1 (2026-12-30) - not yet run on a radio

`tools/snd_probe.c` beeps on each of the 8 playback devices in turn (card 0 dev 0 once, card 0 dev 1 twice, ... card 3
dev 1 eight times), for 10 minutes, and logs what each device accepted. Started by the test launcher
`HfofshbSnnk.sound.ti.sh`, which also saves `mix_ctl` groups and switches of all 4 cards every 6 s, and `pidin arg` and
`sloginfo` every 30 s, so that what the unit changes when a source is selected can be seen. The listener switches
between the unit's sources and counts the beeps: that shows which device reaches the speakers, and with which source.

### In the truck, 2026-12-31 (test build 3, run from USB, 86100-04160 non-JBL)

**What works**

- CarPlay over USB, stable: two sessions without an error once the hub had its own power.
- **Sound over Bluetooth.** With the unit's source on Bluetooth audio, the iPhone itself moves music, Siri and the
  microphone to the unit's Bluetooth: all speakers, the volume knob works, Siri and Apple Maps work, the CarPlay
  picture stays up. In the log the CarPlay media stream ends at that point, and a Siri session opens no CarPlay
  microphone stream.
- Unplug and replug: CarPlay is back in about 20 s from the kept pairing, without "Trust" (change 4 of test build 1).

**CarPlay sound on card 3** (`AA_AUDIO_DEVICE=3,1`, launcher `HfofshbSnnk.card3.ti.sh`)

- The media stream arrives at a good level (peak about 70 % of full scale) and is **heard clearly, from the front
  speakers, only while the unit's own voice recognition session is open** (talk button; it ended when the session
  timed out). So card 3 is the voice / interrupt channel, and what is missing is the call that opens it.

**Power**

- The earlier drops were power, not software: the truck's single USB port cannot feed an iPhone at 24 % battery, a
  hub and the drive. The drive's LED went out the moment the phone was plugged in. With a 12 V charger feeding the
  hub there were no drops.

**Not working**

- Steering wheel next / previous track do nothing while CarPlay is up with Bluetooth audio. They work on plain
  Bluetooth without OpenEntune. No such key press shows in the openentuned log (APPS and HOME do).
- The unit's volume bar is not seen over the CarPlay picture.
- Built-in sound: see below. Callers and the CarPlay microphone path were not retested, since Bluetooth carries both.

**Questions for the project**

1. Which libacua call opens the voice channel on card 3 for an outside stream (`VGuide_*`, `VoiceTransfer_*`)? And
   what makes the DSP take card 1 as the media source?
2. Install on a unit whose slots differ (prog1: 2015 stock, prog2: 0167 stock and active, leftover
   `/fs/sd0/VUPDATA_RESUME.BIN`): is "back up prog2, restore it to prog1 with the Boot Slot Manager, then install"
   the right way?

### Sound test 1, result on the radio (2026-12-31, 86100-04160, non-JBL)

All 4 cards are `mcasp_card`, each with dev 0 (PCM 0) and dev 1 (SW MIX PCM).

| Card | Hardware | Takes samples | Heard |
| :--- | :--- | :--- | :--- |
| 0 | ? | never (`mcasp_trigger: tx serializer not enabled`) | no |
| 1 | 44.1 kHz stereo | yes, unless the stock player holds it | **never** (FM, AM, AUX, USB, BT audio, BT call, voice prompt) |
| 2 | 8 kHz mono | never | no |
| 3 | 44.1 kHz stereo | yes | **only while the unit's own voice prompts play** |

- The stock media player (`io-media-generic`) writes to `/dev/snd/pcmC1D0p` at 44.1 kHz with `mixerC1D0`. While it
  holds the device, `snd_pcm_plugin_params` on card 1 dev 0 and dev 1 fails with `why_failed 10` (NO_CHANNEL).
- The unit's voice prompts are 22050 Hz mono streams that show up as a "PCM Subchannel" group on **card 3**. In both
  windows in which they ran, the beeps of card 3 dev 0 and dev 1 were heard, and those of card 1 were not.
- So on this unit the path OpenEntune plays on (card 1 dev 1) is the media player's card, not the voice prompts',
  and no source that was tried lets it through.
- `libacua.so` exports `VGuide_*` (Register, Play, PlayLoop, Stop, TTSRegister, ...), `VoiceTransfer_*` (Register,
  Play, Pause, Restart, Stop) and `DSPMNG_*` next to the `VoiceIn_*` / `ECNR_*` already used for the microphone.
  Which of them opens the voice channel for an outside stream is not known yet.

Test launcher `HfofshbSnnk.card3.ti.sh` sets `AA_AUDIO_DEVICE=3,1`, to hear CarPlay while a voice prompt plays.

### Open problems

- **No sound from the speakers** (non-JBL Tacoma). Media and call audio arrive, card 1 dev 1 opens at 48 kHz with no
  error or underrun, FM / AM / XM are audible, CarPlay is not. Suspected: the amplifier is not switched to this
  path. Question for the project: what tells the stock system to do that for navigation guidance?
- **Callers hear nothing.** Sound VoiceIn started (list 1, dev 2, ECNR on) and gave 704 frames during a call.
  Whether they were silence is what test build 3 logs.
- **CarPlay drops with everything on one hub.** Solved: it was power, see "In the truck, 2026-12-31".

## Test build 2 (2026-12-30) - WORKS: CarPlay on the screen

iPhone 17 Pro Max, iOS 27.3.1, Entune 86100-04160 (0167), run from USB through a hub. The picture works (touch not confirmed yet), the
longest logged session ran for more than 5 minutes.

**Reading the NCM notifications is what fixed it.** In all 6 starts "network connected" came about 30 ms after the
link was set up, and the first frame went out about 0.12 s later, before CarPlayStartSession. Test build 1 kept
trying to send for 2 s at the same point and nothing was taken. The repeated request (change 3) was never needed.

### Why

Test build 1 on the radio (log of 2026-12-30) ruled out its own theory: the iPhone answers that its NCM data interface
**is** at alternate setting 1. It was the same in configuration 6 and in configuration 5: CarPlayStartSession accepted,
then no frame in, no frame out, for 60 s each.

What is left: the iPhone does not read from the network pipe at all. One thing cp-app never did is read the NCM
function's notifications. `CpUsb.c` opens that endpoint, but the thread that reads it in upstream's `nbt_carplay.c`
(`ncm_notify`) was not carried over.

DiPlay, a separate project, reports the same symptom (the iPhone keeps bulk OUT closed after
CarPlayStartSession) and also came to suspect unread notifications (shihabal3amri/DiPlay pull requests 1463 and 962).
Its author calls that an inference, and so is it here. Only the ideas were used, no code.

### Changes in cp-app

1. **Read the notifications** (`transport/UsbLink.cpp`). A read is always waiting; what the iPhone says
   (connected / disconnected, speed) is logged.
2. **Let the first frame wait** (`usb/CpUsb.c`, `transport/UsbLink.cpp`). It was aborted after 1 s; now it stays with
   the USB stack until the iPhone reads it, which also shows exactly when the link opens.
3. **Ask again if the link opens late** (`session/Session.cpp`). If it opened after CarPlayStartSession and nothing
   came for 3 s, the request is sent once more.
4. NCM parameters are logged. Host test: 3 more checks.

### What to look for in the log

| Line | Meaning |
| :--- | :--- |
| `the iPhone says: network connected` | the notifications are read, the link should open |
| `ncm: first frame out` / `first frame in` | the network link works |
| `ncm: 0 notification(s) read` | the iPhone sent none: the cause is elsewhere |

## Test build 1 (2026-12-30) - tested on the radio, CarPlay did not start

Confirmed working: the live log, pairing kept across a restart, the switch to configuration 5 after 60 s.
Not needed on this iPhone: the explicit SET_INTERFACE (change 1).

### The problem

2016 Tacoma, Entune 2.0 Premium with navigation, non-JBL, 86100-04160, updated to 0167, OpenEntune run from USB.
iPhone 17 Pro Max, iOS 27.3.1, through a USB-C hub (the truck has one port).

- Works: Trust, MFi authentication, iAP2 identification accepted, "CarPlay available", CarPlayStartSession sent.
- Fails: the iPhone never opens the AirPlay connection (waited 177 s). No error on either side.
- Radio log: the first NCM sends (114 bytes) time out, status `0a000000`.
- iPhone log: `airplayd` says "USB eligible: N (No Network Interface)" at every check. The phone is in configuration 6
  and its NCM interface exists, but never becomes active.

So the USB network link between phone and radio never comes up.

**Suspected then, ruled out since:** the iPhone's NCM data interface is not really at alternate setting 1, although
`usbd_select_interface()` reports success. The hub and the newer iPhone are the two differences from the verified
setup, and neither has been ruled out.

### Changes in cp-app

1. **Check the alternate setting** (`usb/CpUsb.c`). After `usbd_select_interface()` the iPhone is asked where it is
   (GET_INTERFACE). If it is not at 1, or does not answer, it gets an explicit SET_INTERFACE. Both are logged.
2. **Try the other USB configuration** (`usb/CpUsb.c`, `session/Session.cpp`). This iPhone offers CarPlay's interfaces
   in configurations 5 and 6; only the highest was ever used. If no network frame arrives within 60 s of
   CarPlayStartSession, the session ends and the next one uses the other configuration. The choice is kept in `/tmp`.
   Before, cp-app waited forever.
3. **Say whether the link is up** (`net/Ncm.c`). The first frame out and the first frame in are logged.
4. **Keep the pairing when run from USB** (`core/Compat.c`). Without an installed payload the state folder could not
   be created, so every start was a new car to the iPhone. It now goes to `/tmp/openentune-carplay` until the radio
   reboots. An installed copy behaves as before, and nothing extra is written to the radio's storage.
5. **Live log** (`util/Log.cpp`). Standard output is written line by line; before, a killed run left nothing behind.

### Tests

- New `apps/carplay/tests/test_usb_host.c`: a pretend iPhone with configurations 5 and 6 (13 checks).
- `scripts/test-cp-app.sh`: everything passes.
- Not covered: the real QNX USB stack.

### Build

`.github/workflows/cp-app.yml` and `scripts/build-cp-app-only.sh` build cp-app alone, without `libscreen.so.1` or a
stock IFS, with luka-dev/qnx65-armv7-toolchain (GCC 8.5). It compiles and links as a QNX ARM program.

### What to look for in the log

| Line | Meaning |
| :--- | :--- |
| `at alternate 0, not 1: SET_INTERFACE` | the suspicion was right |
| `is at alternate 1` | the suspicion was wrong; the cause is elsewhere |
| `ncm: first frame in` | the network link works |
| `no network frame from the iPhone` | still stuck; the other configuration is next |

### Noticed, not changed

- `iap2/Iap2.c`, `build_identification()`: both branches of the `basic` choice use the same message list, so the
  retry after a rejected identification sends the same thing again.
- The installer needs both boot slots to match and room for a full image. On this unit only slot 2 was updated and
  the updater's leftover file fills the space, so the v0.1.3 clean-up prompt is never reached.
