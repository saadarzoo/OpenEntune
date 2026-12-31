# Community changelog: wired CarPlay on newer iPhones

A branch of [OpenEntune](https://github.com/ColtB45/OpenEntune) by ColtB45, starting from v0.1.3 (`d852810`).
It is offered back to the project: take all of it, or any part. License unchanged, GPL-3.0-only. The CarPlay code
this changes comes from nbt_carplay by Valentin Radu; all existing notices stay as they are.

## Test build 2 (2026-12-30) - NOT YET TESTED ON A RADIO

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
