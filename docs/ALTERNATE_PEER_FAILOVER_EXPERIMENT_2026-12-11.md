# Alternate-peer failover experiment

Date: 2026-12-11  
Branch: `experiment/alternate-peer-failover`

## Motivation

The Run 71/72 all-peer-response-suppression experiment failed its 95% origin-only fallback gate under S1 mobility. Artifact analysis showed that some clients could not reliably deliver unicast origin requests to `10.1.1.1` during the transaction window. The experiment suppressed every peer response, so it could not test the central cooperative recovery question: whether a requester can move from an unavailable selected holder to another advertised holder.

## Protocol experiment

This branch adds a bounded sequential retry path for `singleResponder` packet mode:

1. The requester collects cache offers during the existing discovery window.
2. It tries up to three distinct advertised holders, in deterministic address order.
3. Each peer gets a 700 ms response window.
4. A complete, checksum-validated response from any attempted holder terminates the transaction; pending retries become no-ops.
5. If no peer succeeds, the requester invokes the existing bounded origin fallback (up to three origin attempts, 750 ms apart).
6. The overall request deadline is extended to 6 seconds to accommodate the bounded peer and origin attempts.

The requester records `peer_retry_sent` for second and subsequent peer attempts. The trace validator recognizes this event.

## Selective fault injection

A test-only `dropSelectedPeerResponse` option is added. In single-responder mode, the first selected peer request is marked with internal request mode 3. That peer suppresses only that response and increments the injected-drop counter. Subsequent candidate peers receive normal request mode 2 and may respond normally.

The existing `dropPeerResponses` switch remains a separate all-peer suppression control. It is not enabled in the alternate-peer test.

## Controlled topology

The simulation adds a `STATIC` mobility option and `areaX`/`areaY` command-line parameters. The acceptance workflow uses 50 static nodes placed within a 100 m × 100 m area, with the existing 250 m radio range. This creates a controlled connected-topology acceptance scenario, rather than mixing origin reachability failures into the peer-retry acceptance gate.

## Acceptance criteria

The new CI scenario uses ns-3.40, MZCC-1H, packet mode, native OLSR HELLO/ZCDI, one selected peer failure per transaction, 2 KiB objects segmented into 800-byte payloads, 50 nodes, and a 90-second run after a 15-second warm-up.

It requires:
- structural request-trace validation and 50 runtime start/stop markers;
- zero coordinator events;
- positive selected-peer suppression count;
- at least one retry attempt;
- at least one checksum-validated delivery by an alternate peer after a retry;
- at least 95% total checksum-validated peer-or-origin delivery across request transactions.

This is a controlled acceptance witness, not a general MANET reliability proof. The S1 all-peer-suppression result remains a separate reachability stress characterization and must not be presented as equivalent to this connected-topology test.

## Release boundary

The branch is experimental. Do not merge into the production line or claim publication readiness until the CI run completes, its artifact is inspected, and multi-seed/S1/S2/S3 tests validate the retry behavior and its control overhead.
