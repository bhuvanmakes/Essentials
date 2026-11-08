# Firmware (Pilot 1) – PROVISIONAL

Status: compiles with PlatformIO and passes host unit tests. **Not yet run on real hardware.**

## Build and flash
Tested toolchain: PlatformIO Core 6.1.16, `espressif32@6.9.0` (Arduino-ESP32 2.0.17), board env `c3` (`esp32-c3-devkitm-1`).

```bash
pip install platformio==6.1.16
cd firmware
cp include/config.example.h include/config.h   # git-ignored
# edit config.h: unique SSID, strong random password (12-63 chars), confirm SD pins
pio run -e c3                  # build
pio run -e c3 -t upload        # flash over USB-C
pio device monitor -b 115200   # serial log
pio test -e native             # host unit tests (needs a host C++ compiler)
```
If upload fails: hold BOOT, tap RESET, release BOOT, retry.

Expected serial log: `[sd] mount ok`, `[wifi] AP <ssid> up, open http://192.168.4.1/`.
If the password is weak the firmware **refuses to start the AP** and prints why.

## Use
1. Join the Wi-Fi network from `config.h`. Your phone may warn "no internet" and try to switch back to mobile data/other Wi-Fi: choose "stay connected" (or turn mobile data off).
2. Open `http://192.168.4.1/` (plain HTTP, no TLS; anyone with the password can read files).

## Wiring – PENDING board photos
Pins in `config.example.h` (SCK 4, MISO 5, MOSI 6, CS 7) are **unverified examples**. Confirm them against your exact SuperMini pinout. They avoid strapping pins 2/8/9, USB 18/19 and flash pins. Wire SD module VCC/GND/SCK/MISO/MOSI/CS.

**3.3 V caution:** many microSD modules have a 5 V regulator + level shifter. Some work at 3.3 V on VCC, some need 5 V on VCC (signals stay 3.3 V). Check your module before powering; never feed 5 V logic into the C3.

## Behaviour and limits
- Card: FAT32 (8–32 GB). Max file 4 GB − 1 B.
- Uploads stream to `/.ess-tmp/<random>.part`, then rename to the final name on the same card. Existing files are **never overwritten** (409: delete first). Stale `.part` files are removed at boot.
- One request handled at a time (synchronous server), so writes are serialized.
- Names: max 100 bytes, no `/ \ : * ? " < > |`, no control chars, no leading dot/space, no trailing dot/space, no Windows reserved names. Paths max 8 levels.
- Delete needs UI confirmation and `confirm=yes`; root and non-empty folders are refused.
- **Power loss:** FAT32 has no journal. Pulling power mid-write can leave a `.part` file, lost clusters or (rarely) a damaged folder entry. Completed uploads are closed and flushed before rename, but SD cards also cache internally. Run `chkdsk`/`fsck.vfat` on a PC if the card misbehaves.
- `used` space is computed by scanning the FAT, so status may be slow on large cards.
