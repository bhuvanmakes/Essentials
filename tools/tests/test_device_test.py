import hashlib, io, os, sys, tempfile, unittest, argparse
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import device_test as dt


class T(unittest.TestCase):
    def test_multipart(self):
        pre, suf = dt.multipart_parts("file", 'a"b.txt', "XYZ")
        self.assertIn(b'filename="a\\"b.txt"', pre)
        self.assertTrue(pre.startswith(b"--XYZ\r\n") and pre.endswith(b"\r\n\r\n"))
        self.assertEqual(suf, b"\r\n--XYZ--\r\n")

    def test_make_file_hash(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "x")
            sha = dt.make_file(p, 200_000, "s")
            self.assertEqual(os.path.getsize(p), 200_000)
            self.assertEqual(sha, hashlib.sha256(open(p, "rb").read()).hexdigest())
            self.assertEqual(sha, dt.make_file(p, 200_000, "s"))

    def test_unreachable_is_not_run(self):
        a = argparse.Namespace(url="http://127.0.0.1:9", sizes="1", repeat=2, cleanup=True, commit="",
                               card="", device="", distance="", timeout=2)
        rows, perf, code = dt.run(a, out=io.StringIO())
        self.assertEqual(code, 2)
        self.assertTrue(rows and all(r["match"] == "NOT_RUN" for r in rows))
        self.assertEqual(perf, [])

    def test_csv_header_matches_template(self):
        tpl = os.path.join(os.path.dirname(__file__), "..", "..", "data", "integrity.csv")
        self.assertEqual(open(tpl).readline().strip(), ",".join(dt.FIELDS))
        tpl = os.path.join(os.path.dirname(__file__), "..", "..", "data", "performance.csv")
        self.assertEqual(open(tpl).readline().strip(), ",".join(dt.PERF_FIELDS))


if __name__ == "__main__":
    unittest.main()
