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

## Payload integrity — implemented on the acceptance branch, pending build/runtime validation

The acceptance branch now generates deterministic object bytes from the object ID and configured object size. The sender computes a 64-bit FNV-1a digest and includes it in each response datagram or segment. The requester independently regenerates the expected object bytes from the requested object ID and configured size, then checks:
- exact object payload length;
- segment index/count and duplicate-segment consistency;
- a consistent advertised digest across segments;
- complete ordered reassembly; and
- the computed received-content digest against both the advertised digest and the independently computed expected-object digest.

Only after these checks does the requester accept the response and record `payload_hash_valid=1`. This is a deterministic simulation checksum, not a cryptographic authenticity mechanism.

This implementation has been committed to the isolated branch, but it must not be considered validated until the NS-3.40 build and targeted runtime tests pass. The reliability validator remains fail-closed for missing or invalid digest evidence.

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
