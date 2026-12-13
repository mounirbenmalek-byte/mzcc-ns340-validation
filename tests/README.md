# Reliable Cooperative Delivery — acceptance harness

This repository contains a request-level trace validator and a deterministic NS-3.40 acceptance scenario. The validator checks recorded evidence; it does not independently prove that the simulator generated truthful instrumentation.

## Run unit tests

```bash
python -m py_compile tools/validate_delivery_trace.py tools/merge_request_traces.py
python -m unittest discover -s tests -v
```

## Deterministic three-node TR-GATE-01

The feature branch `feat/tr-gate-01-deterministic-20261213` adds an explicit scenario:

```bash
./ns3 run "mzcc --experiment=TR_GATE_01 --outputDir=tr_gate_01"
python3 tools/merge_request_traces.py "tr_gate_01/TR_GATE_01_seed*_node*_request_events.csv" -o tr_gate_01/TR_GATE_01_request_events.csv
python3 tools/validate_delivery_trace.py tr_gate_01/TR_GATE_01_request_events.csv --json
```

The scenario fixes three stationary nodes in one radio neighborhood: node 0 is the content origin, node 1 is preloaded as the only peer holder of object 42, and node 2 issues one deterministic request after the OLSR convergence interval. Random workload generation is disabled. The response payload is generated deterministically from the object ID and byte offset, then checked byte-for-byte by the requester before it is counted as delivered.

The gate workflow additionally asserts:
- exactly one request start and one terminal result;
- terminal state is `peer_delivered`;
- peer response reports holder node 1 and valid payload integrity;
- no `origin_request_sent` event exists for the request.

## Trace schema

Required fields:

`run_id, seed, node_id, request_id, object_id, event, time_s, payload_hash_valid, terminal_state`

Additional fields include `holder_id, response_source, payload_bytes, reason`.

Supported events include `request_started`, `peer_selected`, `peer_request_sent`, `peer_response_received`, `peer_response_rejected`, `peer_timeout`, `fallback_started`, `origin_request_sent`, `origin_response_received`, `fallback_failed`, and `terminal`. Coordinator events `zc_election`, `zc_announce`, and `zc_heartbeat` are rejected in the coordinator-free profile.

## Scientific boundary

The deterministic payload is a synthetic acceptance object, not an application-specific real file. The scenario validates the public MZCC packet-delivery path under a fixed three-node topology. It does not, by itself, establish statistical performance, mobility robustness, the private V61/F02B1 source-to-binary lineage, or the entire TR research claim.

A GitHub Actions PASS is accepted only when the simulation workflow itself completes, the raw request trace is uploaded, and all gate assertions pass. Until that happens, TR-GATE-01 remains unvalidated.
