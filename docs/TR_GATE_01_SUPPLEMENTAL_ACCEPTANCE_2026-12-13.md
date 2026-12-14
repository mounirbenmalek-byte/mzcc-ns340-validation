# TR-GATE-01 — supplemental deterministic peer-delivery evidence (2026-12-13)

## Run identity

- Repository: `mounirbenmalek-byte/mzcc-ns340-validation`
- Workflow: Deterministic TR-GATE-01 peer delivery
- Run: [#12](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49166564359)
- Conclusion: **success**
- Tested branch: `feat/tr-gate-01-deterministic-20261213`
- Tested commit: `7d9bcad7114398c17590bd30a41d6361e0bccc7c`
- Completion: 2026-12-13 21:46:35 UTC
- Evidence artifact: [tr-gate-01-evidence](https://github.com/mounirbenmalek-byte/mzcc-ns340-validation/actions/runs/49166564359/artifacts/16698811480)
- Artifact ID: `16698811480`; size 17,539 bytes; ZIP SHA-256 `b2fe9de2d730a49e75ecd3dc7d5f1ac911924c149ee7f41dcb7b035ce6e8605e`.

## Executed acceptance path

The workflow completed all steps successfully:

1. Request-trace merger and validator unit tests.
2. Fetch, patch, configure and compile ns-3.40 with the MZCC application.
3. Execute the deterministic three-node TR-GATE-01 scenario.
4. Merge per-node request traces and validate the transaction.
5. Upload logs, CSV traces, validation JSON and build evidence.

Scenario parameters reported by the run:

- Three nodes; static-labelled topology; seed 1.
- 25 seconds simulation; zero warm-up.
- Packet-backed UDP content transport.
- Native OLSR HELLO carries the research ZCDI extension.
- One request transaction was recorded.

## Request-level evidence

The merged trace contained five rows and one request. The validator returned:

- `status: PASS`
- `requests: 1`
- `rows: 5`
- `coordinator_events: 0`
- `errors: []`
- `warnings: []`

The workflow's explicit assertions passed:

- exactly one `request_started` event;
- exactly one terminal `peer_delivered` event;
- a `peer_response_received` event with `payload_hash_valid=true` and `holder_id=1`;
- no `origin_request_sent` event.

The workflow printed: **TR-GATE-01 PASS: requester node 2 received object 42 from peer node 1 with deterministic payload integrity; origin not used.**

## Interpretation and limits

This closes the narrow deterministic three-node peer-delivery acceptance requirement for the tested branch and transaction. It demonstrates a request-linked peer response, the recorded payload-integrity check, and absence of an origin request for that transaction.

It does **not** replace Run 108's larger controlled alternate-peer and mobility campaigns, and it does not prove broad reliability across arbitrary MANET conditions or multiple seeds.

The simulator log itself warns that:
- content transport is packet-backed UDP;
- binary ZCDI is carried in the patched native OLSR HELLO;
- control overhead is partly estimated; and
- election and broad end-to-end scientific validation remain separate limitations.

## Source-lineage boundary

The successful run used commit `7d9bcad7114398c17590bd30a41d6361e0bccc7c` on `feat/tr-gate-01-deterministic-20261213`. At the time of consolidation, that branch was one commit behind and 28 commits ahead of `main`; it is **not merged into main**. Therefore:

- cite this as supplemental branch-run evidence;
- do not claim that the tested source commit is the current main release source;
- do not merge the diverged branch wholesale just to record the evidence;
- if the gate implementation is to become part of the maintained source, port the minimal reviewed changes onto a fresh branch from current main and rerun the gate there.

## Release consequence

TR-GATE-01's narrow acceptance criterion is now demonstrated. The project is **not yet a certified final scientific release** because historical private V61/F02B1 and U15-R6 source-to-build-to-binary provenance, complete private archive reconciliation, manuscript review, and formal release review remain separate work items.
