# Reliable Cooperative Delivery — acceptance harness

This directory contains a **trace-validation harness and unit tests** for the MZCC cooperative-delivery acceptance criteria. It does not modify production C++ code, historical U15-R6 data, or create simulation evidence.

## Run the harness

```bash
python -m py_compile tools/validate_delivery_trace.py tools/merge_request_traces.py
python -m unittest discover -s tests -v
```

## Validate an externally generated request trace

Required trace fields:

`run_id, seed, node_id, request_id, object_id, event, time_s, payload_hash_valid, terminal_state`

Recommended additional fields:

`holder_id, holder_age_ms, link_state, response_source, payload_bytes, payload_sha256, fallback_reason, failure_reason`

## Event vocabulary

- `request_started`
- `peer_selected`
- `peer_request_sent`
- `peer_response_received`
- `peer_response_rejected`
- `peer_timeout`
- `fallback_started`
- `origin_request_sent`
- `origin_response_received`
- `fallback_failed`
- `terminal`
- `zc_election`, `zc_announce`, `zc_heartbeat`

Terminal states: `peer_delivered`, `origin_delivered`, `failed_timeout`, `cancelled`.

The validator requires exactly one request start and one terminal event per request, rejects coordinator events, rejects peer success without a valid payload flag, rejects peer-delivered requests that also use the origin, and checks that peer timeouts trigger fallback.

## Merge per-node traces

```bash
python tools/merge_request_traces.py "mzcc_results/E5_seed1_node*_request_events.csv" -o mzcc_results/E5_seed1_request_events.csv
python tools/validate_delivery_trace.py mzcc_results/E5_seed1_request_events.csv --json
```

## Critical implementation limitation — gate is not yet executable end-to-end

The current public simulator source does **not** emit the request-level event CSV schema above. The packet transport checks response identity and datagram/segment lengths, but it does not compute and verify a content digest. The trace validator and its tests are therefore acceptance-harness components only; they cannot be used to claim a successful peer delivery or a successful TR-GATE-01 simulation.

Before TR-GATE-01 can pass, production instrumentation and deterministic payload integrity verification must be implemented in the simulator, then exercised in a deterministic three-node scenario. The resulting raw traces must show a valid peer response for a specific request and no origin request for that same transaction.

A validator PASS means only that a supplied trace satisfies the structural rules. It does not prove that instrumentation is complete, that the payload digest was correctly computed, or that the implementation is correct.