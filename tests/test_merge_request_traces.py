import csv
import tempfile
import unittest
from pathlib import Path
from tools.merge_request_traces import merge


class MergeRequestTracesTests(unittest.TestCase):
    def test_merge_preserves_all_rows_and_header(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            header = ["run_id", "request_id", "event"]
            paths = [root / "node1.csv", root / "node2.csv"]
            for path, request in zip(paths, ["q1", "q2"]):
                with path.open("w", newline="", encoding="utf-8") as stream:
                    writer = csv.writer(stream)
                    writer.writerow(header)
                    writer.writerow(["r1", request, "request_started"])
            output = root / "merged.csv"
            count = merge(paths, output)
            self.assertEqual(count, 2)
            with output.open(newline="", encoding="utf-8") as stream:
                rows = list(csv.DictReader(stream))
            self.assertEqual([row["request_id"] for row in rows], ["q1", "q2"])

    def test_merge_rejects_header_mismatch(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            first, second = root / "a.csv", root / "b.csv"
            first.write_text("run_id,request_id\nr1,q1\n", encoding="utf-8")
            second.write_text("request_id,run_id\nq2,r1\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                merge([first, second], root / "merged.csv")


if __name__ == "__main__":
    unittest.main()
