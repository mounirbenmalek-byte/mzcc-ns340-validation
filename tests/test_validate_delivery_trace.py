import csv
import tempfile
import unittest
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from validate_delivery_trace import validate

FIELDS = [
    "run_id", "seed", "node_id", "request_id", "object_id", "event",
    "time_s", "holder_id", "response_source", "payload_hash_valid",
    "terminal_state",
]


class TraceValidatorTests(unittest.TestCase):
    def check(self, rows):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "trace.csv"
            with path.open("w", newline="", encoding="utf-8") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDS)
                writer.writeheader()
                writer.writerows(rows)
            return validate(path)

    def row(self, event, t, state="", valid="", source="peer"):
        return {
            "run_id": "r1", "seed": "1", "node_id": "2",
            "request_id": "q1", "object_id": "objA", "event": event,
            "time_s": str(t), "holder_id": "3", "response_source": source,
            "payload_hash_valid": valid, "terminal_state": state,
        }

    def test_valid_peer_delivery_without_origin(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("peer_selected", 0.1),
            self.row("peer_request_sent", 0.2),
            self.row("peer_response_received", 0.3, valid="true"),
            self.row("terminal", 0.4, state="peer_delivered"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_peer_delivery_rejects_origin_use(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("peer_request_sent", 0.1),
            self.row("peer_response_received", 0.3, valid="true"),
            self.row("origin_request_sent", 0.31, source="origin"),
            self.row("terminal", 0.4, state="peer_delivered"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("also used origin" in e for e in result["errors"]))

    def test_timeout_requires_fallback(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("peer_request_sent", 0.1),
            self.row("peer_timeout", 1),
            self.row("terminal", 2, state="failed_timeout"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("did not trigger fallback" in e for e in result["errors"]))

    def test_timeout_with_fallback_and_explicit_failure(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("peer_request_sent", 0.1),
            self.row("peer_timeout", 1),
            self.row("fallback_started", 1.01),
            self.row("fallback_failed", 1.8),
            self.row("terminal", 2, state="failed_timeout"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_coordinator_event_fails(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("zc_election", 0.1),
            self.row("terminal", 1, state="cancelled"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertEqual(result["coordinator_events"], 1)

    def test_peer_success_requires_valid_payload(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("peer_request_sent", 0.1),
            self.row("peer_response_received", 0.3, valid="false"),
            self.row("terminal", 0.4, state="peer_delivered"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("validated payload integrity" in e for e in result["errors"]))

    def test_origin_delivery_requires_valid_payload_integrity(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("origin_request_sent", 0.1, source="origin"),
            self.row("origin_response_received", 0.3, valid="false", source="origin"),
            self.row("terminal", 0.4, state="origin_delivered"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("origin_delivered without validated payload integrity" in e
                            for e in result["errors"]))

    def test_origin_delivery_with_valid_payload_integrity(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("origin_request_sent", 0.1, source="origin"),
            self.row("origin_response_received", 0.3, valid="true", source="origin"),
            self.row("terminal", 0.4, state="origin_delivered"),
        ])
        self.assertEqual(result["status"], "PASS")

    def test_duplicate_terminal_fails(self):
        result = self.check([
            self.row("request_started", 0),
            self.row("terminal", 1, state="cancelled"),
            self.row("terminal", 1.1, state="cancelled"),
        ])
        self.assertEqual(result["status"], "FAIL")
        self.assertTrue(any("exactly one terminal" in e for e in result["errors"]))


if __name__ == "__main__":
    unittest.main()
