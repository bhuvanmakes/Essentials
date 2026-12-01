# Essentials, An on body edc storage option

Minimal, self-contained, wearable personal storage. Open hardware and firmware, under the [MIT License](LICENSE).

This is the canonical repository: [bhuvanmakes/Essentials](https://github.com/bhuvanmakes/Essentials). It replaces the retired `bhuvanbagwe/Essentials-An-on-body-edc-storage-option` URL.

**Status (8 Nov 2026): firmware written and compiles; not yet tested on hardware. See [firmware/README.md](firmware/README.md).** The default branch includes the Pilot 1 firmware from `feature/pilot1-firmware`.

Wi-Fi AP passwords are **not** stored in this repository. Copy `firmware/include/config.example.h` to `firmware/include/config.h` (gitignored) and set your own SSID and a strong password before flashing.

## Vision
Carry useful digital storage everywhere, worn as a bracelet or built into an everyday accessory. Collect, transfer, access and back up files from any phone or computer, through a browser, with no app.

## Pilot 1 scope (target 30 Nov 2026)
USB-powered bench prototype, not a bracelet, no battery.

- ESP32-C3 SuperMini → SPI → microSD module → microSD card (8–32 GB, FAT32)
- Wi-Fi access point (WPA2) hosting a browser file manager
- Browse, upload, download, delete, create folders, show capacity/usage
- Files survive power cycling; speed and power are measured, not promised

The C3's USB-C is for power and programming only. Wired USB mass storage needs an ESP32-S3/S2 (later stage).

## Future (not November commitments)
USB mass storage (S3), battery, BLE discovery, automatic phone backup, encryption, bracelet enclosure, custom PCB with 64–128 GB eMMC/NAND.

## Docs
- [Roadmap and task owners](docs/roadmap.md)
- [Firmware build/flash](firmware/README.md), [API](docs/api.md), [Measurement guide](docs/measurement.md)
- [Decisions](docs/decisions.md)
- [Test plan](docs/test-plan.md) and [data templates](data/)
- [Session log](docs/session-log.md)
- [Release checklist](docs/release-checklist.md)
- [Portfolio outline](docs/portfolio-outline.md)
- [Paper outline](docs/paper-outline.md)

## Budget
User target ₹500–1,000 for Pilot 1 parts (not yet checked against real prices).
