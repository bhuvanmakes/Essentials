# Decisions

| ID | Decision | Status | Why |
|----|----------|--------|-----|
| D1 | Pilot 1 on ESP32-C3 SuperMini + SPI microSD | Accepted | Cheap, available, proves Wi-Fi storage before custom PCB |
| D2 | No USB mass storage in Pilot 1 | Accepted | C3 USB is serial/JTAG only. S3 (or S2) later for wired access |
| D3 | When USB MSC comes: one owner of the filesystem at a time (USB *or* Wi-Fi) | Accepted for later | Two raw mounts at once corrupt FAT |
| D4 | FAT32, 8–32 GB card | Accepted | Readable everywhere; files >4 GB not supported |
| D5 | Upload streamed to `name.part`, renamed on finish, same filesystem | Proposed | No whole-file buffers in RAM; incomplete uploads never look complete. Power loss can still leave a stray .part or FAT damage |
| D6 | SD module voltage | Open | Many modules have a 5 V regulator/level shifter; must confirm it works at 3.3 V or feed it correctly |
| D7 | AP with WPA2 password; password not committed (set in local config file, git-ignored) | Proposed | Basic access control; real encryption is future |
| D8 | Plain HTTP, no TLS; captive portal optional | Proposed | C3 resources; phone may drop the AP if it has no internet – note in docs |
| D9 | Serialized writes, path traversal checks, free-space check before upload, explicit delete confirm | Proposed | Data safety |
| D10 | Licences: MIT firmware, CERN-OHL-S/P hardware, CC BY 4.0 docs | Pending Bhuvan's approval | – |
| D11 | Framework (Arduino-ESP32 vs ESP-IDF) | Open | Decide in firmware spec |
