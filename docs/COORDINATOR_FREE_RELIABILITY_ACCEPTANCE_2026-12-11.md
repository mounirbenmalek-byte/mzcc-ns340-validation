# Coordinator-free reliable-delivery acceptance matrix

Status: test specification only. No production source changes and no new simulation results are claimed by this document.

## Release invariants

1. No Zone Coordinator is elected, announced, heartbeated, or required in the certified distributed profile.
2. Every node makes its own cache and peer-selection decisions from local state and received bounded metadata.
3. A peer response counts as delivered only after the requester validates request identity, object identity, expected payload length/content, and terminal request state.
4. A failed or stale peer attempt must not suppress origin/discovery fallback.
5. Every request has exactly one terminal outcome: peer-delivered, origin-delivered, failed-timeout, or explicitly cancelled.
6. ON/OFF treatment runs use the same source revision, build configuration, workload, topology, seed, and measurement instrumentation; only the cooperation treatment differs.

## Matrix

| ID | Scenario | Injection / setup | Required evidence | Pass condition |
|---|---|---|---|---|
| CF-01 | Coordinator-free startup | Run distributed profile across all nodes | election/announce/heartbeat event counters and packet trace | all coordinator events = 0; traffic and requests continue |
| CF-02 | Local cache hit | Request object present locally | request trace and response outcome | no network fetch; one successful terminal result |
| RD-01 | Fresh symmetric holder | Holder advertises object and OLSR reports symmetric link | requestId, selected holder, response source, payload hash | peer payload validated; origin not used |
| RD-02 | Stale holder | Expire holder metadata before request | metadata age, rejection reason, fallback events | stale candidate rejected; request resolves by fallback or explicit failure |
| RD-03 | Asymmetric/unusable link | Holder metadata exists but link is not symmetric | OLSR neighbor state, selection trace | holder not selected in link-aware mode |
| RD-04 | Lost peer response | Drop targeted response | drop trace, timer, fallback, final outcome | fallback starts; one terminal outcome; no false peer success |
| RD-05 | Peer unreachable | Drop request or remove route | send/error/timeout and fallback trace | fallback starts within bounded timeout |
| RD-06 | Mobility / partition | Move holder out of range or partition nodes | topology changes, link expiry, request trace | stale path not treated as success; fallback/failure recorded |
| RD-07 | Duplicate peer replies | Deliver duplicate response packets | duplicate counter and request state | only one accepted payload; no double count |
| RD-08 | Late peer reply | Reply after fallback/origin response | response timing and terminal-state trace | late reply ignored; no second terminal result |
| RD-09 | Corrupt/truncated payload | Modify payload bytes or length | expected/received size and hash | invalid payload rejected; fallback remains eligible |
| RD-10 | No peer available | Empty/expired holder inventory | candidate set and fallback trace | origin/discovery path attempted |
| RD-11 | Fallback failure | Drop origin/discovery response too | both failure causes and final timeout | explicit failed terminal outcome; no false delivery |
| ST-01 | Treatment isolation | ON/OFF paired runs | source/build hashes, config diff, seeds | only cooperation flag/path differs; same instrumentation |
| ST-02 | Metric reconciliation | Aggregate request-level events | raw per-request CSV + aggregate CSV | counters and rates reconcile exactly |
| ST-03 | Overhead accounting | Capture actual control packets | packet sizes, headers, retransmissions | distinguish measured bytes from estimates |
| ST-04 | Reproducibility | Repeat frozen campaign | commit, compiler, ns-3 hash, commands, seeds | independent replay reproduces raw outcomes within declared stochastic variation |

## Required per-request trace schema

At minimum:
- `run_id, seed, node_id, request_id, object_id, start_time`
- `holder_inventory_version, holder_id, holder_age_ms, link_state`
- `peer_request_tx, peer_response_rx, response_source, payload_bytes, payload_hash_valid`
- `peer_timeout, fallback_trigger, fallback_target, fallback_response_rx`
- `terminal_state, terminal_time, terminal_source, failure_reason`

Use stable numeric enums or documented strings. Do not infer delivery from a peer-response counter alone.

## Reporting rules

- Report denominators and confidence intervals for delivery success, fallback success, timeout and false-success rates.
- Keep packet-mode RTT separate from synthetic application-level latency.
- Report measured wire overhead separately from estimated protocol overhead.
- Preserve raw traces and all failed runs.
- Do not claim coordinator-free operation based only on a policy name; prove coordinator event count is zero in traces.
- Do not claim reliable fallback from code inspection or aggregate resynchronization counters alone.

## Exit gate

The release is eligible for reliability certification only after CF-01, RD-01–RD-11 and ST-01–ST-04 pass on a frozen source revision and the evidence bundle is independently reproducible.
