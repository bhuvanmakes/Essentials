#!/usr/bin/env python3
"""Essentials device test runner (stdlib only, Python 3.9+).

Runs against a real device over Wi-Fi. If the device is unreachable, every test
is recorded as NOT_RUN (never PASS).

Example:
  python3 tools/device_test.py --url http://192.168.4.1 --sizes 1,10 --repeat 5 \
      --card "SanDisk 16GB" --device "Pixel 6 Chrome" --cleanup
Only files/folders created by this run (inside /ess-test-<id>) are ever deleted,
and only when --cleanup is given.
"""
import argparse, csv, datetime, hashlib, http.client, json, os, secrets, sys, tempfile, time
import urllib.parse, urllib.request

CHUNK = 64 * 1024
FIELDS = ["date", "test_id", "firmware_commit", "card_model", "file_name", "size_bytes",
          "sha256_original", "sha256_result", "match", "notes"]
PERF_FIELDS = ["date", "firmware_commit", "client_device", "direction", "size_bytes", "seconds",
               "throughput_KBps", "distance_m", "notes"]


def multipart_parts(field, filename, boundary):
    """Return (prefix, suffix) bytes for a single-file multipart body."""
    safe = filename.replace("\\", "\\\\").replace('"', '\\"')
    prefix = (f"--{boundary}\r\nContent-Disposition: form-data; name=\"{field}\"; "
              f"filename=\"{safe}\"\r\nContent-Type: application/octet-stream\r\n\r\n").encode("utf-8")
    suffix = f"\r\n--{boundary}--\r\n".encode()
    return prefix, suffix


def make_file(path, size, seed):
    """Deterministic pseudo-random file; returns sha256."""
    h = hashlib.sha256()
    block = hashlib.sha256(seed.encode()).digest() * (CHUNK // 32)
    with open(path, "wb") as f:
        left = size
        while left:
            b = block[: min(left, CHUNK)]
            f.write(b); h.update(b); left -= len(b)
            block = hashlib.sha256(block[:32]).digest() * (CHUNK // 32)
    return h.hexdigest()


class Device:
    def __init__(self, url, timeout=60):
        u = urllib.parse.urlparse(url)
        self.host, self.port, self.base = u.hostname, u.port or 80, url.rstrip("/")
        self.timeout = timeout

    def _req(self, method, path, **params):
        q = urllib.parse.urlencode(params)
        req = urllib.request.Request(f"{self.base}{path}?{q}", method=method, data=b"" if method == "POST" else None)
        try:
            with urllib.request.urlopen(req, timeout=self.timeout) as r:
                return r.status, json.loads(r.read() or b"{}")
        except urllib.error.HTTPError as e:
            try: body = json.loads(e.read())
            except Exception: body = {}
            return e.code, body

    def status(self): return self._req("GET", "/api/status")
    def list(self, path): return self._req("GET", "/api/list", path=path)
    def mkdir(self, path): return self._req("POST", "/api/mkdir", path=path)
    def delete(self, path): return self._req("POST", "/api/delete", path=path, confirm="yes")

    def upload(self, local, directory, name):
        size = os.path.getsize(local)
        boundary = "ess" + secrets.token_hex(12)
        pre, suf = multipart_parts("file", name, boundary)
        c = http.client.HTTPConnection(self.host, self.port, timeout=self.timeout)
        q = urllib.parse.urlencode({"dir": directory, "size": size})
        t0 = time.monotonic()
        c.putrequest("POST", f"/api/upload?{q}")
        c.putheader("Content-Type", f"multipart/form-data; boundary={boundary}")
        c.putheader("Content-Length", str(len(pre) + size + len(suf)))
        c.endheaders()
        c.send(pre)
        with open(local, "rb") as f:
            while b := f.read(CHUNK):
                c.send(b)
        c.send(suf)
        r = c.getresponse(); body = r.read(); c.close()
        return r.status, time.monotonic() - t0, body

    def download(self, path):
        h = hashlib.sha256(); n = 0
        t0 = time.monotonic()
        with urllib.request.urlopen(f"{self.base}/api/download?" + urllib.parse.urlencode({"path": path}),
                                    timeout=self.timeout) as r:
            while b := r.read(CHUNK):
                h.update(b); n += len(b)
        return h.hexdigest(), n, time.monotonic() - t0


def run(args, out=sys.stdout):
    now = lambda: datetime.datetime.now().isoformat(timespec="seconds")
    rows, perf = [], []
    sizes = [int(float(s) * 1024 * 1024) for s in args.sizes.split(",") if s]
    tests = [f"T3-{s}B-r{i+1}" for s in sizes for i in range(args.repeat)]
    def row(tid, status, name="", size="", a="", b="", note=""):
        rows.append(dict(date=now(), test_id=tid, firmware_commit=args.commit, card_model=args.card,
                         file_name=name, size_bytes=size, sha256_original=a, sha256_result=b,
                         match=status, notes=note))
    dev = Device(args.url, args.timeout)
    try:
        code, st = dev.status()
        reachable = code == 200 and st.get("sd_ok")
        reason = "" if reachable else f"status {code} sd_ok={st.get('sd_ok')}"
    except Exception as e:
        reachable, reason = False, f"device unreachable: {e}"
    if not reachable:
        for t in ["status", "mkdir", "list"] + tests + ["traversal", "delete"]:
            row(t, "NOT_RUN", note=reason)
        print(f"NOT RUN: {reason}", file=out)
        return rows, perf, 2

    run_dir = f"/ess-test-{secrets.token_hex(3)}"
    row("status", "PASS", note=f"total={st.get('total')} free={st.get('free')}")
    c, _ = dev.mkdir(run_dir); row("mkdir", "PASS" if c == 200 else "FAIL", note=f"http {c} {run_dir}")
    created = []
    with tempfile.TemporaryDirectory() as td:
        for s in sizes:
            local = os.path.join(td, f"f{s}.bin")
            sha = make_file(local, s, f"{s}")
            for i in range(args.repeat):
                tid, name = f"T3-{s}B-r{i+1}", f"f{s}-{i+1}.bin"
                try:
                    c, secs, body = dev.upload(local, run_dir, name)
                    if c != 200:
                        row(tid, "FAIL", name, s, sha, "", f"upload http {c} {body[:80]!r}"); continue
                    created.append(f"{run_dir}/{name}")
                    perf.append(dict(date=now(), firmware_commit=args.commit, client_device=args.device,
                                     direction="upload", size_bytes=s, seconds=f"{secs:.3f}",
                                     throughput_KBps=f"{s/1024/secs:.1f}", distance_m=args.distance,
                                     notes="incl. HTTP+multipart overhead"))
                    got, n, secs = dev.download(f"{run_dir}/{name}")
                    perf.append(dict(date=now(), firmware_commit=args.commit, client_device=args.device,
                                     direction="download", size_bytes=n, seconds=f"{secs:.3f}",
                                     throughput_KBps=f"{n/1024/secs:.1f}", distance_m=args.distance,
                                     notes="incl. HTTP overhead"))
                    row(tid, "PASS" if got == sha and n == s else "FAIL", name, s, sha, got)
                except Exception as e:
                    row(tid, "FAIL", name, s, sha, "", f"error: {e}")
    c, lst = dev.list(run_dir)
    names = {e["name"] for e in lst.get("entries", [])} if c == 200 else set()
    expected = {p.rsplit("/", 1)[1] for p in created}
    row("list", "PASS" if c == 200 and expected <= names else "FAIL", note=f"{len(names)} entries")
    c, _ = dev.list("/../"); row("traversal", "PASS" if c == 400 else "FAIL", note=f"http {c}")
    if args.cleanup:
        bad = [p for p in created if dev.delete(p)[0] != 200]
        c, _ = dev.delete(run_dir)
        row("delete", "PASS" if not bad and c == 200 else "FAIL", note=f"{len(bad)} file failures, dir http {c}")
    else:
        row("delete", "NOT_RUN", note=f"--cleanup not given; test files left in {run_dir}")
    fails = sum(r["match"] == "FAIL" for r in rows)
    print(f"{sum(r['match']=='PASS' for r in rows)} PASS, {fails} FAIL, "
          f"{sum(r['match']=='NOT_RUN' for r in rows)} NOT_RUN", file=out)
    return rows, perf, 1 if fails else 0


def append_csv(path, fields, rows):
    new = not os.path.exists(path) or os.path.getsize(path) == 0
    with open(path, "a", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        if new: w.writeheader()
        w.writerows(rows)


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--url", default="http://192.168.4.1")
    p.add_argument("--sizes", default="1", help="MB, comma separated, e.g. 1,10,100")
    p.add_argument("--repeat", type=int, default=1, help="e.g. 50 for the repeat test")
    p.add_argument("--cleanup", action="store_true", help="delete ONLY files this run created")
    p.add_argument("--commit", default="", help="firmware git commit")
    p.add_argument("--card", default="", help="microSD card model")
    p.add_argument("--device", default="", help="client device + OS")
    p.add_argument("--distance", default="", help="metres from device")
    p.add_argument("--timeout", type=float, default=120)
    p.add_argument("--data-dir", default=os.path.join(os.path.dirname(__file__), "..", "data"))
    a = p.parse_args(argv)
    rows, perf, code = run(a)
    append_csv(os.path.join(a.data_dir, "integrity.csv"), FIELDS, rows)
    if perf: append_csv(os.path.join(a.data_dir, "performance.csv"), PERF_FIELDS, perf)
    return code


if __name__ == "__main__":
    sys.exit(main())
