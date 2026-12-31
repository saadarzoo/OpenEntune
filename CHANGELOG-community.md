# Community changelog: wired CarPlay on newer iPhones

A branch of [OpenEntune](https://github.com/ColtB45/OpenEntune) by ColtB45, starting from v0.1.3 (`d852810`).
It is offered back to the project: take all of it, or any part. License unchanged, GPL-3.0-only. The CarPlay code
this changes comes from nbt_carplay by Valentin Radu; all existing notices stay as they are.

## Test build 1 (2026-12-30) - NOT YET TESTED ON A RADIO

### The problem

2016 Tacoma, Entune 2.0 Premium with navigation, non-JBL, 86100-04160, updated to 0167, OpenEntune run from USB.
iPhone 17 Pro Max, iOS 27.3.1, through a USB-C hub (the truck has one port).

- Works: Trust, MFi authentication, iAP2 identification accepted, "CarPlay available", CarPlayStartSession sent.
- Fails: the iPhone never opens the AirPlay connection (waited 177 s). No error on either side.
- Radio log: the first NCM sends (114 bytes) time out, status `0a000000`.
- iPhone log: `airplayd` says "USB eligible: N (No Network Interface)" at every check. The phone is in configuration 6
  and its NCM interface exists, but never becomes active.

So the USB network link between phone and radio never comes up.

**Suspected, not proven:** the iPhone's NCM data interface is not really at alternate setting 1, although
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
- Not covered: the 60 s switch-over, and the real QNX USB stack.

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
