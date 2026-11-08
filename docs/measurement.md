# How to measure (record real values only)

## Speed
`python3 tools/device_test.py --url http://192.168.4.1 --sizes 1,10 --repeat 3 --commit <git sha> --card "<card>" --device "<laptop + OS>" --distance 1 --cleanup`
Writes `data/integrity.csv` and `data/performance.csv`. Times include HTTP/multipart overhead and Wi-Fi conditions; note distance and obstacles. Add `100` to sizes only when you have time (slow).
Repeat test: `--sizes 1 --repeat 50`.

## Power
Put a USB-C inline current meter between the charger/PC and the board. Record into `data/power.csv` for: boot, AP idle (no client), client connected idle, uploading, downloading. Note the meter model; a cheap meter shows averages, not peaks.

## Interrupted upload (T5)
Start a 10 MB upload from the UI, turn off phone Wi-Fi halfway. Then: the file must not appear in the list. Repeat by unplugging the board halfway, replug: card mounts, file absent, serial shows stale `.part` removed.

## Power cycle (T4)
Upload files, wait for "done" in serial, unplug, replug, rerun downloads and compare hashes.
