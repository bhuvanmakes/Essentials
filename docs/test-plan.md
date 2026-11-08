# Test plan (Pilot 1)

Nothing here has been run yet. Record only real results in `data/`.

| ID | Test | Pass criterion | Data file |
|----|------|----------------|-----------|
| T1 | Phone connects to AP | Connects, page loads | compatibility.csv |
| T2 | Browse folders | Listing matches card | compatibility.csv |
| T3 | Upload/download 1, 10, 100 MB | SHA-256 of original = SHA-256 of download | integrity.csv |
| T4 | Power cycle after completed writes | Files still present, hashes match | integrity.csv |
| T5 | Interrupted upload (pull Wi-Fi / power mid-upload) | No corrupt "complete" file; only .part left or nothing; card still mounts | integrity.csv |
| T6 | Path traversal (`../`) | Rejected | integrity.csv |
| T7 | Upload bigger than free space | Rejected before writing | integrity.csv |
| T8 | Two uploads at once | Second waits or is refused, no corruption | integrity.csv |
| T9 | 50 repeated transfers (target chosen, not observed) | 50/50 hashes match | integrity.csv |
| T10 | Speed (up/down, per file size) | Measured and recorded | performance.csv |
| T11 | Power (idle, AP idle, transfer) | Measured with USB meter | power.csv |
| T12 | Android, Windows, Linux, macOS browsers | Record only devices actually tested | compatibility.csv |

Hash commands: `sha256sum file` (Linux), `shasum -a 256 file` (macOS), `certutil -hashfile file SHA256` (Windows).
