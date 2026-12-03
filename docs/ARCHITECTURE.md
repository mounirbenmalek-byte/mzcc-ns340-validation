# MZCC-TR fixed architecture and objectives

## Fixed architecture

MZCC-TR is fully distributed. There is no Zone Coordinator, cluster head, elected leader, central authority, or coordinator fallback.

Every node independently makes cache admission, replacement, and cooperation decisions using its local request history and locally available one-hop neighbor/cache information.

OLSR remains responsible for routing, neighbor/link discovery, topology functions, and packet forwarding. OLSR MPRs are routing/broadcast relays only and must not be interpreted as cache leaders.

HELLO/ZCDI exchanges relevant bounded metadata. It must not introduce leader election or centralized control.

## Conceptual flow

```text
OLSR routing + neighbor/link discovery
                |
          HELLO / ZCDI
                |
      Local one-hop neighbor/cache view
                |
       +--------+--------+
       |        |        |
     Node A   Node B   Node N
       |        |        |
   Local demand and replica awareness
       |        |        |
   Independent local cache decisions
```

Local views may temporarily differ under mobility, loss, asymmetry, partitions, and neighbor expiry. This is expected distributed behavior and must be measured, not hidden.

## Research objectives

1. Design and implement fully distributed cooperative caching for MANETs.
2. Use local request popularity with Time Decay to adapt to temporal demand.
3. Use Replica Rarity / one-hop cache awareness to improve content diversity and reduce unnecessary duplication.
4. Exploit OLSR neighbor/routing information and HELLO/ZCDI metadata without introducing a coordinator.
5. Evaluate precisely defined cache-hit metrics, end-to-end latency/RTT, timeouts, delivery success, control overhead, robustness under mobility, and cache diversity.
6. Compare fairly against relevant baselines and reproducible related work.
7. Perform ablations isolating Time Decay, Replica Rarity, and their combination.
8. Produce reproducible NS-3.40 experiments with documented seeds, scenarios, parameters, logs, raw CSVs, and statistical analysis.

## Experimental guardrails

- NS-3.40 exclusively; OLSR remains the routing protocol.
- Preserve distinctions between MZCC-1H, DZAR, DZAR-V2, and E32.
- E32 is a link-aware DZAR hypothesis; retain it only if matched experiments demonstrate lower end-to-end retrieval latency without unacceptable delivery loss or control overhead.
- No mass campaign before implementation and instrumentation are validated.
- No scientific claim is accepted solely because a workflow exits successfully.
