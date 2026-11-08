# Roadmap: Pilot 1 by 30 Nov, open source ~3 Dec 2026

## Status (8 Nov 2026)
- Task 5 firmware spec: done (firmware/README.md, docs/api.md).
- Tasks 7, 8, 9 software: **implemented and compiled, host unit tests pass. NOT tested on a device.** Needs Bhuvan to flash and test.
- Task 3 wiring: example pins in config, **pending board photos/pinout check**.
- Device test runner + measurement guide ready (tools/, docs/measurement.md).
- Pilot 1 is **not** achieved yet.


Owners: **B** = Bhuvan (hardware, real tests), **A** = Assistant (docs, design, code support), **J** = joint.
Firmware coding by A starts only after Bhuvan's explicit go-ahead.
Assumptions: parts arrive by 14 Nov; Bhuvan has ~5–7 h/week. Last 2–3 days are buffer.

## Week 1 (8–15 Nov): parts and bring-up
| # | Task | Owner | Due | Acceptance | Est. B effort |
|---|------|-------|-----|------------|---------------|
| 1 | Inventory parts on hand; order missing ones | B | 10 Nov | List in session log, order placed | 1 h |
| 2 | Confirm exact SuperMini board + SD module (photos of both sides, listing link) | B | 11 Nov | Photos in media/ | 0.5 h |
| 3 | Verify pinout from board docs, write wiring table (no guessed pins) | A | 12 Nov | hardware/wiring.md with source links | – |
| 4 | Check SD module 3.3 V compatibility (regulator / level shifter) | J | 12 Nov | Decision D6 updated | 0.5 h |
| 5 | Firmware design spec (AP, HTTP routes, streaming upload, .part finalize) | A | 13 Nov | docs/firmware-spec.md | review 0.5 h |
| 6 | Wire, flash SD card test sketch, list card contents | B | 15 Nov | Photo + serial log | 2 h |

**Gate 15 Nov:** board boots, SD card readable over SPI. If parts are late, the plan moves by the delay and optional UI items get cut (never integrity tests).

## Week 2 (16–22 Nov): firmware core
| # | Task | Owner | Due | Acceptance | Est. B effort |
|---|------|-------|-----|------------|---------------|
| 7 | Firmware: AP + browse/download/upload/delete/mkdir/usage | A (code) + B (flash) | 20 Nov | All functions work from one phone | 2 h |
| 8 | Safety: path traversal block, free-space check, one write at a time, delete confirmation | A | 20 Nov | Test cases T5–T8 pass | – |
| 9 | Reproducible build/flash instructions | A | 21 Nov | Fresh clone → flashed device by following docs | 0.5 h check |
| 10 | First integrity run (1/10 MB hash compare) | B | 22 Nov | data/integrity.csv rows | 1 h |

**Gate 22 Nov:** all core functions work and hashes match on at least one device. Otherwise drop optional items (captive portal, UI polish).

## Week 3 (23–30 Nov): tests, measurements, demo
| # | Task | Owner | Due | Acceptance | Est. B effort |
|---|------|-------|-----|------------|---------------|
| 11 | Full test plan: power cycle, interrupted upload, 50 repeats, 100 MB | B | 26 Nov | CSVs filled | 3 h |
| 12 | Speed and power measurement | B | 27 Nov | data/performance.csv, data/power.csv | 1.5 h |
| 13 | Cross-device checks on what is available (Android/Win/Linux/macOS) | B | 27 Nov | data/compatibility.csv (untested = blank) | 1 h |
| 14 | Results summary, known issues, limits | A | 28 Nov | docs/results.md from real data only | – |
| 15 | Demo video + build photos | B | 29 Nov | media/ | 2 h |
| – | Buffer | J | 30 Nov | – | – |

**Gate 30 Nov (Pilot 1):** core functions, integrity tests passed, logs filled, reproducible flash, bench demo recorded.

## Release (1–5 Dec, target 3 Dec)
| # | Task | Owner | Due |
|---|------|-------|-----|
| 16 | Release checklist (licence approval, secret audit) | J | 2 Dec |
| 17 | Bhuvan confirms switch to public | B | 3 Dec |
| 18 | Portfolio page, Instructables/YouTube/X drafts | A drafts, B publishes | 5 Dec |

**Total Bhuvan effort estimate: ~18–22 h over 3.5 weeks.**
