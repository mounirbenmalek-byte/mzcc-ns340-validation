# Peer-response suppression fault-injection acceptance test

Date: 2026-12-11

## Purpose

Exercise the cooperative request fallback path when cache peers receive a request and have the object, but deliberately suppress their content response. The authoritative origin response path remains enabled.

## Injection boundary

This is deterministic **application-layer responder suppression**, not a physical/MAC/PHY packet-loss model and not a cryptographic attack. The test-only `dropPeerResponses` flag defaults to false. When enabled, `SendPacketResponse` suppresses only responses for cache hits; origin responses (`cacheHit == false`) are not suppressed. The run exports an aggregate `injectedPeerResponseDrops` counter.

## Acceptance conditions

The separate CI scenario must establish all of the following:

1. Exactly 50 per-node request traces are present and non-empty.
2. The merged request trace passes structural validation with 50 runtime nodes and zero coordinator events.
3. The injected peer-response suppression counter is greater than zero.
4. At least one peer request is issued.
5. Every peer request in this deterministic test is followed by an origin request.
6. Origin fallback uses at most three attempts, spaced 750 ms apart, within a 4-second request deadline; retries stop automatically when a complete payload is accepted.
7. At least 95% of peer-attempted requests terminate as checksum-validated `origin_delivered` in this bounded CI scenario.
8. No request terminates as `peer_delivered`, because all cache peer responses are suppressed.

## Reproducibility

The scenario uses ns-3.40, E18/MZCC-1H, seed 1, 50 nodes, S1 mobility, 90-second simulation, 15-second warm-up, packet mode, native OLSR HELLO/ZCDI, 2 KiB objects split into 800-byte segments. The request deadline is 4 seconds and the origin fallback permits up to three attempts at 750 ms intervals. The baseline acceptance scenario remains unchanged and runs first.

## Interpretation

A PASS demonstrates that the instrumented application takes the origin fallback path and accepts checksum-validated origin content under deliberate cache-peer response suppression for this bounded deterministic run. It does not establish resilience to arbitrary network partitions, PHY loss, Byzantine peers, multi-seed reliability, or a performance improvement. Those require separate campaigns.
