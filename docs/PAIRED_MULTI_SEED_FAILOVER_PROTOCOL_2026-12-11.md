# Paired multi-seed failover validation protocol

Date: 2026-12-11  
Branch: `experiment/paired-failover-multiseed`

## Purpose

Run a paired controlled-topology comparison of the one-peer fallback baseline against bounded alternate-peer failover. Both modes inject suppression of the first selected cache response. The only intended protocol difference is the maximum number of distinct peer attempts before origin fallback.

## Modes

- One-peer baseline: `maxPeerAttempts=1`. After the first selected peer is suppressed, the requester proceeds to origin fallback.
- Alternate-peer mode: `maxPeerAttempts=3`. After the first selected peer is suppressed, the requester may try up to two additional distinct advertised holders before origin fallback.

The configurable attempt limit is exposed through `SetMaxPeerAttempts` and the `--maxPeerAttempts` simulation argument. Values are clamped to at least one.

## Paired scenario

For each seed 1–10, run both modes with identical:
- ns-3.40 build and protocol configuration;
- 50 nodes in a 100 m × 100 m STATIC topology;
- 90 s simulation, 15 s warm-up;
- MZCC-1H, packet-backed content, native OLSR HELLO/ZCDI;
- single-responder discovery and first-selected-peer response suppression;
- catalog 10, cache size 5, 2 KiB objects, 800-byte segments;
- request rate 0.2 requests/s/node.

Each run writes to an isolated output directory. The validator checks all 50 per-node traces, structural trace validity, terminal outcomes, checksum-validated deliveries, selected-peer fault injection, and summary CSV metrics.

## Primary paired outcomes

- pooled checksum-validated delivery success;
- successful alternate-peer deliveries after retry;
- origin fallback request count;
- peer delivery count;
- mean response latency;
- total overhead and ZCDI payload rate.

The campaign requires both modes to retain at least 95% controlled-topology delivery success, requires a positive alternate-peer retry and successful retry delivery count, and requires fewer origin fallback requests in the three-attempt mode than in the one-peer baseline.

## Scope and caveats

This is a paired ten-seed STATIC-topology acceptance campaign. It isolates the failover mechanism from mobility partitions and does not by itself establish general MANET reliability. Subsequent S1/S2/S3 campaigns are still required. The campaign reports descriptive paired differences; inferential claims require a pre-specified statistical analysis across the paired seed observations.

The experiment branch remains isolated from production and must not be merged before code review, CI completion, artifact inspection, and mobility testing.
