// Copy to config.h (git-ignored) and edit:  cp include/config.example.h include/config.h
#pragma once

// ---- Wi-Fi access point ----
// Firmware REFUSES to start the AP if the password is weak (<12 chars, placeholder,
// one repeated char). Use a unique random password. Never commit config.h.
#define ESS_AP_SSID      "Essentials-XXXX"
#define ESS_AP_PASSWORD  "CHANGE_ME_TO_A_STRONG_PASSWORD"
#define ESS_AP_CHANNEL   6

// ---- SPI microSD pins: UNVERIFIED EXAMPLES ----
// These are candidate GPIOs only. You MUST confirm them against the pinout of
// YOUR exact SuperMini board (silkscreen/seller docs) before wiring.
// Chosen to avoid strapping pins (GPIO2, 8, 9), USB (18, 19) and flash (11-17).
#define ESS_SD_SCK   4
#define ESS_SD_MISO  5
#define ESS_SD_MOSI  6
#define ESS_SD_CS    7
// SPI clock for the card (Hz). Lower to 4000000 if mounting is flaky.
#define ESS_SD_FREQ  20000000

// Keep at least this many bytes free after an upload.
#define ESS_FREE_MARGIN (1024UL * 1024UL)
