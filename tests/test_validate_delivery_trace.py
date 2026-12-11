import csv
import tempfile
import unittest
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from validate_delivery_trace import validate

FIELDS = ["run_id","seed","node_id","request_id","object_id","event",
          "time_s","holder_id","response_source","payload_hash_valid","terminal_state"]

class TraceValidatorTests(unittest.TestCase):
    def check(self, rows, expected_nodes=None):
        if not any(r["event"] == "runtime_started" for r in rows):
            rows = [self.row("runtime_started", 0), *rows,
                    self.row("runtime_stopped", 99)]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "trace.csv"
            with path.open("w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=FIELDS)
                writer.writeheader()
                writer.writerows(rows)
            return validate(path, expected_nodes=expected_nodes)

    def row(self, event, t, state="", valid=""):
        return dict(run_id="r1", seed="1", node_id="2", request_id="q1",
                    object_id="objA", event=event, time_s=str(t), holder_id="3",
                    response_source="peer", payload_hash_valid=valid,
                    terminal_state=state)

    def test_valid_peer_delivery(self):
        result = self.check([
            self.row("request_started",0),
            self.row("peer_selected",0.1),
            self.row("peer_request_sent",0.2),
            self.row("peer_response_received",0.3,valid="true"),
            self.row("terminal",0.4,state="peer_delivered"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_timeout_requires_fallback(self):
        result = self.check([
            self.row("request_started",0),
            self.row("peer_request_sent",0.1),
            self.row("peer_timeout",1),
            self.row("terminal",2,state="failed_timeout"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("did not trigger fallback" in e for e in result["errors"]))


    def test_peer_timeout_with_origin_request_is_valid_fallback(self):
        result = self.check([
            self.row("request_started",0),
            self.row("peer_request_sent",0.1),
            self.row("peer_timeout",0.8),
            self.row("origin_request_sent",0.9),
            self.row("origin_response_received",1.2,valid="true"),
            self.row("terminal",1.3,state="origin_delivered",valid="true"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_peer_timeout_with_discovery_fallback_is_valid(self):
        result = self.check([
            self.row("request_started",0),
            self.row("peer_request_sent",0.1),
            self.row("peer_timeout",0.8),
            self.row("fallback_started",0.9),
            self.row("origin_request_sent",1.0),
            self.row("origin_response_received",1.2,valid="true"),
            self.row("terminal",1.3,state="origin_delivered",valid="true"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_coordinator_event_fails(self):
        result = self.check([
            self.row("request_started",0),
            self.row("zc_election",0.1),
            self.row("terminal",1,state="cancelled"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertEqual(result["coordinator_events"], 1)

    def test_peer_success_requires_valid_payload(self):
        result = self.check([
            self.row("request_started",0),
            self.row("peer_response_received",0.3,valid="false"),
            self.row("terminal",0.4,state="peer_delivered"),
        ])
        self.assertEqual(result["status"], "FAIL")



    def test_origin_delivery_requires_valid_payload_integrity(self):
        result = self.check([
            self.row("request_started",0),
            self.row("origin_request_sent",0.1),
            self.row("origin_response_received",0.3,valid="false"),
            self.row("terminal",0.4,state="origin_delivered",valid="false"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("origin_delivered without validated payload integrity" in e
                            for e in result["errors"]))

    def test_origin_delivery_with_valid_payload_integrity(self):
        result = self.check([
            self.row("request_started",0),
            self.row("origin_request_sent",0.1),
            self.row("origin_response_received",0.3,valid="true"),
            self.row("terminal",0.4,state="origin_delivered",valid="true"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_expected_runtime_node_coverage(self):
        result = self.check([
            self.row("request_started",0),
            self.row("terminal",1,state="cancelled"),
        ], expected_nodes=2)
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("expected 2 runtime nodes" in e for e in result["errors"]))

if __name__ == "__main__":
    unittest.main()
