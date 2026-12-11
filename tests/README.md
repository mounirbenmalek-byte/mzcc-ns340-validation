# Reliable Cooperative Delivery — acceptance harness

This branch adds a strict, request-level trace validator and unit tests. It does not modify production C++ code or historical U15-R6 data.

## Run

```bash
python -m unittest discover -s tests -v
python tools/validate_delivery_trace.py path/to/request_events.csv --json
```

## Required trace fields

`run_id, seed, node_id, request_id, object_id, event, time_s, payload_hash_valid, terminal_state`

Recommended additional fields: `holder_id, holder_age_ms, link_state, response_source, payload_bytes, payload_sha256, fallback_reason, failure_reason`.

## Event vocabulary

- `request_started`
- `peer_selected`
- `peer_request_sent`
- `peer_response_received`
- `peer_response_rejected`
- `peer_timeout`
- `fallback_started`
- `origin_response_received`
- `fallback_failed`
- `terminal`
- `zc_election`, `zc_announce`, `zc_heartbeat`

Terminal states: `peer_delivered`, `origin_delivered`, `failed_timeout`, `cancelled`.

The validator requires exactly one request start and one terminal event per request, rejects coordinator events, rejects peer success without a validated payload, and checks that peer timeouts trigger fallback. It also checks the minimal event evidence for origin delivery.

## Interpretation limits

A PASS means only that the provided event log satisfies these structural rules. It does not prove that instrumentation is complete, that payload hashes were computed correctly, or that the implementation is correct. Instrumentation and actual fault-injection scenarios must be added to the ns-3 scenario before using this validator for scientific claims.
