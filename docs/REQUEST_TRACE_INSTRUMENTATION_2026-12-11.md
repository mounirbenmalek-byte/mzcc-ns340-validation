# Request-level trace instrumentation — 2026-12-11

## Scope

This change adds observability to packet-mode MZCC transactions on the isolated `feature/reliable-delivery-acceptance` branch. It does not change request routing, response acceptance, cache decisions, timeouts, or historical U15-R6 data.

Each application node writes one file:

`<outputDir>/<experiment>_seed<seed>_node<node>_request_events.csv`

The per-node files are merged with `tools/merge_request_traces.py` before validation.

## Events recorded

- Runtime markers: `runtime_started`, `runtime_stopped`.
- Request lifecycle: `request_started`, `peer_selected`, `peer_request_sent`.
- Fallback: `fallback_started`, `origin_request_sent`, `fallback_failed`.
- Responses and outcomes: `peer_response_received`, `origin_response_received`, `peer_timeout`, `request_timeout`, `terminal`.
- Coordinator audit: `zc_election`, `zc_announce`, `zc_heartbeat`.

Rows include run, seed, node, request, object, simulation time, optional holder/source, payload-integrity flag, and terminal state.

## Critical integrity limitation — fail closed

The inspected current `SendPacketResponse` implementation appends zero-filled bytes to the response datagram. The receive path checks datagram length and, in segmented mode, segment count/index/length. It does not compute and compare an object-content digest.

Accordingly, instrumentation leaves `payload_hash_valid` blank (unverified) for every received response. The validator requires a positive integrity result before accepting either `peer_delivered` or `origin_delivered`; therefore these current transport outcomes deliberately fail the reliability acceptance gate.

This is intentional: a correctly sized response is not proof that the correct object bytes were delivered. Do not change the flag to true until deterministic object content and end-to-end digest verification are implemented and tested.

## Coordinator-free interpretation

The source records election, announcement-receive, and heartbeat events where those code paths execute. A zero count in a complete trace is useful evidence only when all expected node runtime markers are present and the correct distributed profile was used. The current validator records coordinator events as a global invariant violation.

## Run instructions

After building and running an ns-3 packet-mode scenario:

```bash
python tools/merge_request_traces.py "mzcc_results/E5_seed1_node*_request_events.csv" -o mzcc_results/E5_seed1_request_events.csv
python tools/validate_delivery_trace.py mzcc_results/E5_seed1_request_events.csv --json
```

A FAIL caused by unverified payload integrity is the expected and scientifically correct result until digest verification is implemented.

## Explicit exclusions

- Local cache hits are handled before `BeginPacketRequest` and are not represented in this packet-miss trace.
- This instrumentation does not inject faults.
- This instrumentation does not prove that all requests terminate correctly under mobility, duplicate replies, late replies, or partition.
- No new performance campaign is claimed.
