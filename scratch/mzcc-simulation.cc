/* ==========================================================================
 * MZCC NS-3.40 Main Simulation — Complete Experiment Suite E1-E18
 * File: mzcc-simulation.cc
 * Authors: Mounir Benmalek, Abdelouahab Attia
 *          LMSE Laboratory, University Mohamed El Bachir El Ibrahimi
 *
 * Revision v2 — Corrections for rank-A publication:
 *   E14: CacheData cooperative baseline  (Yin & Cao, 2006)
 *   E15: CachePath cooperative baseline  (Yin & Cao, 2006)
 *   E16: HybridCache baseline            (Yin & Cao, 2006)
 *   E17: ZCBaseline (zone 1-hop)         (Tang et al., 2005)
 *   E18: MZCC-1H (ZC-free ablation)      (this work)
 *   C5:  Extended CSV with full overhead breakdown
 *
 * Usage:
 *   ./ns3 run "mzcc --experiment=E5 --seed=1 --policy=MZCC_LRU"
 *   ./ns3 run "mzcc --experiment=E14 --seed=1 --policy=CACHE_DATA"
 *   ./ns3 run "mzcc --experiment=ALL_COOP --seed=1"  # runs E14..E18
 * ========================================================================== */

#include "mzcc-cache-app.h"

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/ipv4-list-routing.h"
#include "ns3/olsr-routing-protocol.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/olsr-helper.h"
#include "ns3/wifi-module.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("MzccSimulation");

// ============================================================
// Global parameters struct — fully documented for reproducibility
// ============================================================
struct SimParams {
    // Experiment
    std::string experiment;
    std::string mobility;       // "S1", "S2", "S3", "SUMO", "CRAWDAD"
    std::string policy;         // "LRU","LFU","MZCC_LRU","MZCC_LFU","Discovery",
                                //  "CACHE_DATA","CACHE_PATH","HYBRID_CACHE","ZC_BASELINE","MZCC_1H"
    uint32_t    seed;

    // Network topology
    uint32_t    nNodes;
    double      areaX, areaY;
    double      radioRange;     // 250 m (IEEE 802.11b @ 15 dBm)
    uint32_t    nZones;         // m = 5 logical zones (200x200m each)
    uint32_t    nodesPerZone;   // nNodes / nZones

    // Mobility (Random Waypoint)
    double      speedMin, speedMax;   // m/s
    double      pauseMin, pauseMax;   // seconds — added for reproducibility

    // OLSR parameters (RFC 3626 compliant)
    double      helloInterval;  // T_HELLO = 2s (RFC 3626 default)
    double      tcInterval;     // TC_INTERVAL = 5s (RFC 3626 default)
    double      holdTime;       // NEIGHB_HOLD_TIME = 3*T_HELLO = 6s

    // Content model
    uint32_t    catalogSize;    // P = 1000
    uint32_t    cacheSize;      // C_max = 50 objects (5% of catalog)
    double      zipfBeta;       // β = 0.8 (Zipf exponent)
    double      requestRate;    // 0.5 req/s per node (Poisson process)
    uint32_t    segmentBytes = 0;
    bool        singleResponder = false;
    double      objectSizeKB;   // Average content object size (8 KB)
    bool        packetMode;      // explicit UDP content transactions, not oracle
    bool        nativeZcdi;      // actual ZCDI extension in modified OLSR HELLO
    bool        linkAwareDzar = false; // E32: require current symmetric OLSR neighbor for targeted lookup
    uint32_t    dzarGraceMs = 350; // E33: targeted-response grace period before discovery fallback
    bool        adaptiveDzarGrace = false; // E34: local EWMA-based grace adaptation
    bool        temporalZcdiAggregation = false; // E36: process queued HELLO snapshots and smooth neighbor demand
    bool        prioritizeHolderAdvertisements = false; // E37: put locally held objects first in advertised Top-K

    // MZCC parameters
    uint32_t    adaptiveDegree = 0;
    uint32_t    zcdiVariant = 0;
    bool oneHopLfu = false;
    bool packetCooperation = true;
    double      alpha;          // Default alpha for exploratory runs; E34-E36 use explicit frozen values
    double      W;              // W = 30s (sliding window = 15×T_HELLO)
    uint32_t    K;              // K = 5 (Top-K entries in ZCDI TLV)
    double      theta;          // θ = 0.10 (ZC election hysteresis 10%)

    // Simulation timing
    double      simTime;        // 360s total
    double      warmupTime;     // 60s warmup (excluded from stats)

    // Experiment-specific
    double      zcFailureTime;  // E11: ZC failure injection time
    double      alphaValue;     // E8: specific alpha for sensitivity sweep
    double      wValue;         // E9: specific W for sensitivity sweep
    uint32_t    kValue;         // E10: specific K for sensitivity sweep
    uint32_t    nNodesScalability; // E12: nodes for scalability sweep

    // Physical layer
    std::string phyDataRate;    // "DsssRate1Mbps" (IEEE 802.11b)
    std::string phyStandard;    // "WIFI_STANDARD_80211b"
    double      txPowerDbm;     // 15.0 dBm
    double      rxSensitivityDbm; // -85.0 dBm
    double      frequency;      // 2.4e9 Hz
    std::string propagationModel; // "FriisPropagationLossModel"

    // Output
    std::string outputDir;

    SimParams() :
        experiment("E5"), mobility("S2"), policy("MZCC_LRU"), seed(1),
        nNodes(50), areaX(1000.0), areaY(1000.0),
        radioRange(250.0), nZones(5), nodesPerZone(10),
        speedMin(2.0), speedMax(8.0), pauseMin(10.0), pauseMax(60.0),
        helloInterval(2.0), tcInterval(5.0), holdTime(6.0),
        catalogSize(1000), cacheSize(50), zipfBeta(0.8),
        requestRate(0.5), objectSizeKB(8.0), packetMode(false), nativeZcdi(false),
        alpha(0.4), W(30.0), K(5), theta(0.10),
        simTime(360.0), warmupTime(60.0),
        zcFailureTime(-1.0), alphaValue(0.4), wValue(30.0), kValue(5),
        nNodesScalability(50),
        phyDataRate("DsssRate1Mbps"), phyStandard("802.11b"),
        txPowerDbm(15.0), rxSensitivityDbm(-85.0), frequency(2.4e9),
        propagationModel("FriisPropagationLossModel"),
        outputDir("mzcc_results") {}
};

// ============================================================
// Apply mobility scenario presets
// ============================================================
void ApplyMobilityPreset(SimParams& p) {
    if (p.mobility == "S1") {
        p.speedMin = 0.5; p.speedMax = 2.0;
        p.pauseMin = 20.0; p.pauseMax = 120.0;  // pedestrian: longer pauses
    } else if (p.mobility == "S2") {
        p.speedMin = 2.0; p.speedMax = 8.0;
        p.pauseMin = 10.0; p.pauseMax = 60.0;   // urban traffic
    } else if (p.mobility == "S3") {
        p.speedMin = 8.0; p.speedMax = 20.0;
        p.pauseMin = 2.0; p.pauseMax = 20.0;    // vehicular: shorter pauses
    }
}

// ============================================================
// WiFi setup — IEEE 802.11b with Friis propagation
// ============================================================
NetDeviceContainer SetupWifi(NodeContainer& nodes, const SimParams& p) {
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211b);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                  "DataMode", StringValue(p.phyDataRate),
                                  "ControlMode", StringValue(p.phyDataRate));

    // Default() already installs LogDistance loss. Start empty so Friis
    // is the only propagation loss model, as specified by the experiment.
    YansWifiChannelHelper channel;
    channel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    channel.AddPropagationLoss("ns3::FriisPropagationLossModel",
                               "Frequency", DoubleValue(p.frequency));

    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());
    phy.Set("TxPowerStart", DoubleValue(p.txPowerDbm));
    phy.Set("TxPowerEnd",   DoubleValue(p.txPowerDbm));
    phy.Set("RxSensitivity",DoubleValue(p.rxSensitivityDbm));

    WifiMacHelper mac;
    mac.SetType("ns3::AdhocWifiMac");

    return wifi.Install(phy, mac, nodes);
}

// ============================================================
// OLSR routing setup (RFC 3626 compliant)
// ============================================================
Ipv4InterfaceContainer SetupOlsr(NodeContainer& nodes,
                                  NetDeviceContainer& devices,
                                  const SimParams& p) {
    OlsrHelper olsr;
    olsr.Set("HelloInterval", TimeValue(Seconds(p.helloInterval)));
    olsr.Set("TcInterval",    TimeValue(Seconds(p.tcInterval)));
    // ns-3.40 OLSR exposes HelloInterval and TcInterval, but NOT a
    // NeighHoldTime TypeId attribute. OLSR derives the neighbor hold
    // interval internally (RFC 3626). Do not Set() an unknown attribute.

    Ipv4StaticRoutingHelper staticRouting;
    Ipv4ListRoutingHelper list;
    list.Add(staticRouting, 0);
    list.Add(olsr, 10);

    InternetStackHelper internet;
    internet.SetRoutingHelper(list);
    internet.Install(nodes);

    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.1.1.0", "255.255.255.0");
    return ipv4.Assign(devices);
}

// ============================================================
// RWP Mobility setup
// ============================================================
void SetupRWPMobility(NodeContainer& nodes, const SimParams& p) {
    MobilityHelper mobility;

    Ptr<RandomRectanglePositionAllocator> posAlloc =
        CreateObject<RandomRectanglePositionAllocator>();
    Ptr<UniformRandomVariable> xRv = CreateObject<UniformRandomVariable>();
    xRv->SetAttribute("Min", DoubleValue(0.0));
    xRv->SetAttribute("Max", DoubleValue(p.areaX));
    Ptr<UniformRandomVariable> yRv = CreateObject<UniformRandomVariable>();
    yRv->SetAttribute("Min", DoubleValue(0.0));
    yRv->SetAttribute("Max", DoubleValue(p.areaY));
    posAlloc->SetX(xRv);
    posAlloc->SetY(yRv);
    mobility.SetPositionAllocator(posAlloc);

    std::ostringstream speedStr, pauseStr;
    speedStr << "ns3::UniformRandomVariable[Min=" << p.speedMin
             << "|Max=" << p.speedMax << "]";
    pauseStr << "ns3::UniformRandomVariable[Min=" << p.pauseMin
             << "|Max=" << p.pauseMax << "]";

    mobility.SetMobilityModel("ns3::RandomWaypointMobilityModel",
        "Speed",  StringValue(speedStr.str()),
        "Pause",  StringValue(pauseStr.str()),
        "PositionAllocator", PointerValue(posAlloc));

    mobility.Install(nodes);
}

// ============================================================
// Compute zone ID for a node based on position
// Zone layout: nZones zones, each areaX/sqrt(nZones) × areaY/sqrt(nZones)
// ============================================================
uint32_t ComputeZoneId(Ptr<Node> node, const SimParams& p) {
    Ptr<MobilityModel> mob = node->GetObject<MobilityModel>();
    Vector pos = mob->GetPosition();
    uint32_t nZonesX = (uint32_t)std::sqrt((double)p.nZones);
    uint32_t nZonesY = p.nZones / nZonesX;
    uint32_t zx = std::min((uint32_t)(pos.x / (p.areaX / nZonesX)), nZonesX-1);
    uint32_t zy = std::min((uint32_t)(pos.y / (p.areaY / nZonesY)), nZonesY-1);
    return zy * nZonesX + zx;
}

// ============================================================
// Install MZCC Cache Applications
// ============================================================
std::vector<Ptr<MzccCacheApp>> InstallMzccApps(
    NodeContainer& nodes, const Ipv4InterfaceContainer& interfaces,
    const SimParams& p) {

    std::vector<Ptr<MzccCacheApp>> apps(p.nNodes);

    // Map policy string to enum
    CachePolicy policy = POLICY_MZCC_LRU;
    if      (p.policy == "LRU")          policy = POLICY_LRU;
    else if (p.policy == "LFU")          policy = POLICY_LFU;
    else if (p.policy == "MZCC_LRU")     policy = POLICY_MZCC_LRU;
    else if (p.policy == "MZCC_LFU")     policy = POLICY_MZCC_LFU;
    else if (p.policy == "Discovery")    policy = POLICY_DISCOVERY;
    else if (p.policy == "CACHE_DATA")   policy = POLICY_CACHE_DATA;
    else if (p.policy == "CACHE_PATH")   policy = POLICY_CACHE_PATH;
    else if (p.policy == "HYBRID_CACHE") policy = POLICY_HYBRID_CACHE;
    else if (p.policy == "ZC_BASELINE")  policy = POLICY_ZC_BASELINE;
    else if (p.policy == "MZCC_1H")      policy = POLICY_MZCC_1H;
    else if (p.policy == "MZCC_DZAR")    policy = POLICY_MZCC_DZAR;

    for (uint32_t i = 0; i < p.nNodes; ++i) {
        Ptr<MzccCacheApp> app = CreateObject<MzccCacheApp>();

        // Zone assignment
        uint32_t zoneId = i / p.nodesPerZone;  // Simple sequential assignment
        if (zoneId >= p.nZones) zoneId = p.nZones - 1;

        app->SetPolicy(policy);
        app->SetAlpha(p.alpha);
        app->SetAdaptiveDegree(p.adaptiveDegree);
        app->SetZcdiVariant(p.zcdiVariant);
        app->SetFactorialControls(p.oneHopLfu, p.packetCooperation);
        app->SetSlidingWindow(p.W);
        app->SetTopK(p.K);
        app->SetCatalogSize(p.catalogSize);
        app->SetCacheSize(p.cacheSize);
        app->SetZipfBeta(p.zipfBeta);
        app->SetRequestRate(p.requestRate);
        app->SetNodeIndex(i);
        app->SetZoneId(zoneId);
        app->SetZoneSize(p.nodesPerZone);
        app->SetHelloInterval(p.helloInterval);
        app->SetHysteresis(p.theta);
        app->SetWarmupTime(p.warmupTime);
        // E11 injection and time-series are orchestrated once per simulation.
        app->SetZcFailureTime(-1.0);
        app->SetPacketMode(p.packetMode);
        app->SetNativeHelloZcdi(p.nativeZcdi);
        app->SetLinkAwareDzar(p.linkAwareDzar);
        app->SetDzarGraceMs(p.dzarGraceMs);
        app->SetAdaptiveDzarGrace(p.adaptiveDzarGrace);
        app->SetTemporalZcdiAggregation(p.temporalZcdiAggregation);
        app->SetPrioritizeHolderAdvertisements(p.prioritizeHolderAdvertisements);
        if (p.nativeZcdi) {
            Ptr<Ipv4> ipv4 = nodes.Get(i)->GetObject<Ipv4>();
            Ptr<Ipv4ListRouting> list = DynamicCast<Ipv4ListRouting>(ipv4->GetRoutingProtocol());
            NS_ABORT_MSG_IF(!list, "Native ZCDI requires Ipv4ListRouting");
            Ptr<olsr::RoutingProtocol> routing;
            for (uint32_t k = 0; k < list->GetNRoutingProtocols(); ++k) {
                int16_t priority = 0;
                routing = DynamicCast<olsr::RoutingProtocol>(list->GetRoutingProtocol(k, priority));
                if (routing) break;
            }
            NS_ABORT_MSG_IF(!routing, "Native ZCDI requires OLSR RoutingProtocol");
            app->SetOlsrRouting(routing);
        }
        app->SetContentOrigin(p.packetMode && i == 0);
        app->SetOriginAddress(interfaces.GetAddress(0));
        app->SetObjectBytes(static_cast<uint32_t>(p.objectSizeKB * 1024.0));
        app->SetSegmentBytes(p.segmentBytes);
        app->SetSingleResponder(p.singleResponder);

        // C4: Enable ZC-free mode for MZCC-1H
        if (p.policy == "MZCC_1H") app->SetNoZC(true);
        if (p.policy == "MZCC_DZAR") app->SetNoZC(true);

        // Build neighbor set (nodes in same zone)
        std::vector<uint32_t> neighbors;
        for (uint32_t j = 0; j < p.nNodes; ++j) {
            if (j != i && (j / p.nodesPerZone) == zoneId) {
                neighbors.push_back(j);
            }
        }
        app->SetNeighborSet(neighbors);
        std::vector<Ipv4Address> zonePeers;
        for (uint32_t j = 0; j < p.nNodes; ++j) {
            if (j != i && std::min(j / p.nodesPerZone, p.nZones - 1) == zoneId)
                zonePeers.push_back(interfaces.GetAddress(j));
        }
        app->SetZonePeerAddresses(zonePeers);

        nodes.Get(i)->AddApplication(app);
        app->SetStartTime(Seconds(0.0));
        app->SetStopTime(Seconds(p.simTime));

        apps[i] = app;
    }

    // EXPLORATORY ORACLE: application pointers model logical-zone availability
    // only. They are NOT dynamic OLSR one-hop neighbors or wire transmissions.
    // Wire all policies that currently consult m_neighborApps; otherwise MZCC
    // gets an empty vector and can never obtain a nonlocal cache hit.
    // Replace this entire mechanism with ns-3 packet exchange for publication.
    bool needsNeighborApps = (p.policy == "ZC_BASELINE" ||
                               p.policy == "CACHE_PATH" ||
                               p.policy == "HYBRID_CACHE" ||
                               p.policy == "CACHE_DATA" ||
                               p.policy == "Discovery" ||
                               p.policy == "LRU" ||
                               p.policy == "LFU" ||
                               p.policy == "MZCC_LRU" ||
                               p.policy == "MZCC_LFU" ||
                               p.policy == "MZCC_1H");
    if (needsNeighborApps) {
        for (uint32_t i = 0; i < p.nNodes; ++i) {
            uint32_t zoneId = i / p.nodesPerZone;
            std::vector<Ptr<MzccCacheApp>> nbApps;
            for (uint32_t j = 0; j < p.nNodes; ++j) {
                if (j != i && (j / p.nodesPerZone) == zoneId) {
                    nbApps.push_back(apps[j]);
                }
            }
            apps[i]->SetNeighborApps(nbApps);
        }
    }

    return apps;
}

// Coordinator convergence is measured from sampled application roles,
// not inferred from elections or from a single end-of-run observation.
struct ZcConvergenceSamples {
    uint64_t oneCoordinator = 0;
    uint64_t noCoordinator = 0;
    uint64_t multipleCoordinators = 0;
};

void SampleZcConvergence(const std::vector<Ptr<MzccCacheApp>>* apps,
                         uint32_t nodesPerZone,
                         uint32_t zones,
                         Time interval,
                         ZcConvergenceSamples* samples)
{
    std::vector<uint32_t> leaders(zones, 0);
    for (uint32_t i = 0; i < apps->size(); ++i) {
        const uint32_t zone = std::min(i / nodesPerZone, zones - 1);
        if ((*apps)[i]->IsZoneCoordinator()) ++leaders[zone];
    }
    for (auto leadersInZone : leaders) {
        if (leadersInZone == 0) ++samples->noCoordinator;
        else if (leadersInZone == 1) ++samples->oneCoordinator;
        else ++samples->multipleCoordinators;
    }
    Simulator::Schedule(interval, &SampleZcConvergence,
                        apps, nodesPerZone, zones, interval, samples);
}

// E11 observer is measurement-only; it does not elect a replacement.
struct E11Observation {
    int64_t failedNode = -1;
    int64_t failedZone = -1;
    double injectedAt = -1.0;
    double firstRecoveryAt = -1.0;
};
void InjectOneZc(const std::vector<Ptr<MzccCacheApp>>* apps,
                 uint32_t nodesPerZone, uint32_t zones,
                 E11Observation* observation) {
    std::vector<uint32_t> counts(zones, 0);
    for (uint32_t i = 0; i < apps->size(); ++i)
        if ((*apps)[i]->IsZoneCoordinator())
            ++counts[std::min(i / nodesPerZone, zones - 1)];
    // Select the lowest-ID non-origin coordinator in a zone with exactly one.
    for (uint32_t i = 1; i < apps->size(); ++i) {
        uint32_t zone = std::min(i / nodesPerZone, zones - 1);
        if (counts[zone] == 1 && (*apps)[i]->IsZoneCoordinator()) {
            observation->failedNode = i;
            observation->failedZone = zone;
            observation->injectedAt = Simulator::Now().GetSeconds();
            (*apps)[i]->InjectCoordinatorFailure();
            std::cout << "E11 injected node=" << i << " zone=" << zone
                      << " t=" << Simulator::Now().GetSeconds() << std::endl;
            return;
        }
    }
    std::cout << "E11 NOT INJECTED: no eligible unique non-origin coordinator" << std::endl;
}
void TraceE11(const std::vector<Ptr<MzccCacheApp>>* apps,
              uint32_t nodesPerZone, uint32_t zones, E11Observation* observation,
              std::ofstream* out) {
    for (uint32_t zone = 0; zone < zones; ++zone) {
        uint32_t count = 0;
        int64_t leader = -1;
        uint64_t requests = 0, hits = 0, responses = 0, timeouts = 0;
        for (uint32_t i = 0; i < apps->size(); ++i) {
            if (std::min(i / nodesPerZone, zones - 1) != zone) continue;
            const auto& app = (*apps)[i];
            if (app->IsZoneCoordinator()) { ++count; leader = i; }
            const auto& st = app->GetStats();
            requests += st.totalRequests; hits += st.zoneHits;
            responses += st.packetResponses; timeouts += st.packetTimeouts;
        }
        if (observation->injectedAt >= 0 && observation->firstRecoveryAt < 0 &&
            static_cast<int64_t>(zone) == observation->failedZone && count == 1 &&
            leader != observation->failedNode)
            observation->firstRecoveryAt = Simulator::Now().GetSeconds();
        *out << Simulator::Now().GetSeconds() << "," << zone << ","
             << count << "," << (count == 1 ? leader : -1) << ","
             << observation->failedNode << "," << observation->failedZone << ","
             << requests << "," << hits << "," << responses << "," << timeouts << "\n";
    }
    Simulator::Schedule(Seconds(1), &TraceE11, apps, nodesPerZone, zones, observation, out);
}

// ============================================================
// CSV output helper
// ============================================================
void WriteHeader(std::ofstream& csv) {
    csv << "experiment,seed,policy,mobility,nNodes,speedMin,speedMax,"
        << "alpha,W,K,theta,"
        << "zoneHitRatio,globalHitRatio,meanLatencyMs,stdLatencyMs,"
        // C5: Extended overhead columns
        << "zcdiPayloadBps,macOverheadBps,retxOverheadBps,"
        << "hmacBps,zcElectionBps,discoveryOverheadBps,totalOverheadBps,"
        << "zcElections,zcFailures,recoveryTimeMs,zcdiStaleness,"
        << "totalRequests,zoneHits,cacheMisses,measurementMode,"
        << "packetResponses,packetTimeouts,meanResponseRttMs,"
        << "meanDecisionLatencyMs,meanGraceWaitMs,meanPostDispatchMs,"
        << "decisionLatencySamples,graceWaitSamples,postDispatchSamples,"
        << "meanTargetedResponseRttMs,meanFallbackCacheResponseRttMs,meanOriginResponseRttMs,"
        << "targetedResponseSamples,fallbackCacheResponseSamples,originResponseSamples,"
        << "candidateExpiredRejections,candidateNonSymmetricRejections,"
        << "dzarTargetedRequests,dzarFallbacks,dzarNoCandidateFallbacks,"
        << "dzarGraceTimeoutFallbacks,dzarTargetedResponses,"
        << "nativeZcdiEnabled,nativeZcdiReceived,"
        << "zcSingleSamples,zcMissingSamples,zcSplitBrainSamples,zcInjectedFailures,e11FirstRecoveryMs,"
        << "mzccUdpControlAppBytes,mzccUdpControlDatagrams,mzccUdpControlAppBpsPerNode,"
        << "cacheSize,requestRate,catalogSize,zipfBeta,"
        << "prioritizeHolderAdvertisements,temporalZcdiAggregation,"
        << "evictionDecisions,evictionDiffLru,evictionCandidateCount,"
        << "evictionPositiveZcdi,evictionMinZoneTies,"
        << "singleResponder,packetCooperation,linkAwareDzar,oneHopLfu,"
        << "zcdiVariant,dzarGraceMs,adaptiveDzarGrace\n";
}

void WriteResults(std::ofstream& csv,
                  const SimParams& p,
                  const std::vector<Ptr<MzccCacheApp>>& apps,
                  const ZcConvergenceSamples& convergence,
                  const E11Observation& e11) {
    // Aggregate stats across all nodes
    uint64_t totalReq = 0, totalZoneHits = 0, totalLocalHits = 0;
    uint64_t totalNeighborHits = 0;
    uint64_t totalPacketResponses = 0, totalPacketTimeouts = 0;
    uint64_t totalDzarTargetedRequests = 0, totalDzarFallbacks = 0;
    uint64_t totalDzarNoCandidateFallbacks = 0, totalDzarGraceTimeoutFallbacks = 0;
    uint64_t totalDzarTargetedResponses = 0;
    uint64_t totalNativeZcdiReceived = 0;
    uint64_t evictions=0, diffLru=0, candidates=0, positive=0, minTies=0;
    double totalPacketRttMs = 0.0;
    double totalDecisionLatencyMs = 0.0, totalGraceWaitMs = 0.0, totalPostDispatchMs = 0.0;
    uint64_t decisionLatencySamples = 0, graceWaitSamples = 0, postDispatchSamples = 0;
    double totalTargetedRtt = 0.0, totalFallbackCacheRtt = 0.0, totalOriginRtt = 0.0;
    uint64_t targetedResponseSamples = 0, fallbackCacheResponseSamples = 0, originResponseSamples = 0;
    uint64_t candidateExpiredRejections = 0, candidateNonSymmetricRejections = 0;
    uint64_t totalMisses = 0, totalZcElections = 0, totalZcFailures = 0;
    uint64_t totalInjectedFailures = 0;
    double   totalLatencyMs = 0.0;
    // C5: Extended overhead counters
    uint64_t totalZcdiBytes = 0, totalMacBytes = 0, totalRetxBytes = 0;
    uint64_t totalHmacBytes = 0, totalZcElecBytes = 0, totalDiscBytes = 0;
    uint64_t totalCtrlBytes = 0;
    uint64_t totalMeasuredUdpControlAppBytes = 0;
    uint64_t totalMeasuredUdpControlDatagrams = 0;
    double   totalStaleness = 0.0;
    double   recoveryTimeMs = -1.0;
    std::vector<double> allLatencies;

    for (auto& app : apps) {
        const MzccStats& s = app->GetStats();
        totalReq          += s.totalRequests;
        totalZoneHits     += s.zoneHits;
        totalLocalHits    += s.localHits;
        totalNeighborHits += s.neighborHits;
        totalMisses       += s.cacheMisses;
        totalPacketResponses += s.packetResponses;
        totalNativeZcdiReceived += s.nativeZcdiReceived;
        evictions += s.evictionDecisions; diffLru += s.evictionDiffLru;
        candidates += s.evictionCandidateCount; positive += s.evictionPositiveZcdi;
        minTies += s.evictionMinZoneTies;
        totalPacketTimeouts  += s.packetTimeouts;
        totalDzarTargetedRequests += s.dzarTargetedRequests;
        totalDzarFallbacks += s.dzarFallbacks;
        totalDzarNoCandidateFallbacks += s.dzarNoCandidateFallbacks;
        totalDzarGraceTimeoutFallbacks += s.dzarGraceTimeoutFallbacks;
        totalDzarTargetedResponses += s.dzarTargetedResponses;
        totalPacketRttMs     += s.totalPacketRttMs;
        totalDecisionLatencyMs += s.totalDecisionLatencyMs;
        totalGraceWaitMs += s.totalGraceWaitMs;
        totalPostDispatchMs += s.totalPostDispatchMs;
        decisionLatencySamples += s.decisionLatencySamples;
        graceWaitSamples += s.graceWaitSamples;
        postDispatchSamples += s.postDispatchSamples;
        totalTargetedRtt += s.totalTargetedResponseRttMs;
        totalFallbackCacheRtt += s.totalFallbackCacheResponseRttMs;
        totalOriginRtt += s.totalOriginResponseRttMs;
        targetedResponseSamples += s.targetedResponseSamples;
        fallbackCacheResponseSamples += s.fallbackCacheResponseSamples;
        originResponseSamples += s.originResponseSamples;
        candidateExpiredRejections += s.candidateExpiredRejections;
        candidateNonSymmetricRejections += s.candidateNonSymmetricRejections;
        totalZcElections  += s.zcElections;
        totalZcFailures   += s.zcFailures;
        totalInjectedFailures += s.zcInjectedFailures;
        totalLatencyMs    += s.totalLatencyMs;
        // C5
        totalZcdiBytes    += s.zcdiBeaconBytes;
        totalMacBytes     += s.macOverheadBytes;
        totalRetxBytes    += s.retransmissionBytes;
        totalHmacBytes    += s.hmacBytes;
        totalZcElecBytes  += s.zcElectionBytes;
        totalDiscBytes    += s.discoveryBytes;
        totalCtrlBytes    += s.totalControlBytes;
        totalMeasuredUdpControlAppBytes += s.measuredUdpControlAppBytes;
        totalMeasuredUdpControlDatagrams += s.measuredUdpControlDatagrams;
        totalStaleness    += s.zcdiStaleness;
        double rec = s.GetRecoveryTimeMs();
        if (rec > 0 && recoveryTimeMs < 0) recoveryTimeMs = rec;
        for (double l : s.latencySamples) allLatencies.push_back(l);
    }

    double n = (double)p.nNodes;
    double zhr = (totalReq > 0) ? (double)totalZoneHits / (double)totalReq : 0.0;
    // Global cache hit ratio includes local AND cooperative neighbor hits.
    double ghr = (totalReq > 0)
        ? (double)(totalLocalHits + totalNeighborHits) / (double)totalReq : 0.0;
    double meanLat = (totalReq > 0) ? totalLatencyMs / (double)totalReq : 0.0;
    double avgStaleness = totalStaleness / n;
    double meanResponseRttMs = totalPacketResponses > 0
        ? totalPacketRttMs / static_cast<double>(totalPacketResponses) : 0.0;
    double meanDecisionLatencyMs = decisionLatencySamples > 0
        ? totalDecisionLatencyMs / static_cast<double>(decisionLatencySamples) : 0.0;
    double meanGraceWaitMs = graceWaitSamples > 0
        ? totalGraceWaitMs / static_cast<double>(graceWaitSamples) : 0.0;
    double meanPostDispatchMs = postDispatchSamples > 0
        ? totalPostDispatchMs / static_cast<double>(postDispatchSamples) : 0.0;
    double meanTargetedResponseRttMs = targetedResponseSamples > 0
        ? totalTargetedRtt / static_cast<double>(targetedResponseSamples) : 0.0;
    double meanFallbackCacheResponseRttMs = fallbackCacheResponseSamples > 0
        ? totalFallbackCacheRtt / static_cast<double>(fallbackCacheResponseSamples) : 0.0;
    double meanOriginResponseRttMs = originResponseSamples > 0
        ? totalOriginRtt / static_cast<double>(originResponseSamples) : 0.0;

    double stdLat = 0.0;
    if (allLatencies.size() > 1) {
        double var = 0.0;
        for (double l : allLatencies) var += (l - meanLat) * (l - meanLat);
        stdLat = std::sqrt(var / (allLatencies.size() - 1));
    }

    // C5: Per-node per-second overhead breakdown
    double activeDur = p.simTime - p.warmupTime;
    auto bps = [&](uint64_t bytes) -> double {
        return (activeDur > 0) ? (double)bytes / activeDur / n : 0.0;
    };
    double zcdiPayBps  = bps(totalZcdiBytes);
    double macOhBps    = bps(totalMacBytes);
    double retxBps     = bps(totalRetxBytes);
    double hmacBps     = bps(totalHmacBytes);
    double zcElecBps   = bps(totalZcElecBytes);
    double discOhBps   = bps(totalDiscBytes);
    double totalOhBps  = bps(totalCtrlBytes);

    csv << p.experiment << "," << p.seed << "," << p.policy << ","
        << p.mobility << "," << p.nNodes << ","
        << p.speedMin << "," << p.speedMax << ","
        << p.alpha << "," << p.W << "," << p.K << "," << p.theta << ","
        << std::fixed << std::setprecision(6)
        << zhr << "," << ghr << ","
        << meanLat << "," << stdLat << ","
        // C5: Extended overhead columns
        << zcdiPayBps << "," << macOhBps << "," << retxBps << ","
        << hmacBps << "," << zcElecBps << "," << discOhBps << "," << totalOhBps << ","
        << totalZcElections << "," << totalZcFailures << ","
        << recoveryTimeMs << "," << avgStaleness << ","
        << totalReq << "," << totalZoneHits << "," << totalMisses << ","
        << (p.packetMode ? "udp_packet_rtt" : "synthetic_oracle") << ","
        << totalPacketResponses << "," << totalPacketTimeouts << ","
        << meanResponseRttMs << "," << meanDecisionLatencyMs << ","
        << meanGraceWaitMs << "," << meanPostDispatchMs << ","
        << decisionLatencySamples << "," << graceWaitSamples << ","
        << postDispatchSamples << "," << meanTargetedResponseRttMs << ","
        << meanFallbackCacheResponseRttMs << "," << meanOriginResponseRttMs << ","
        << targetedResponseSamples << "," << fallbackCacheResponseSamples << ","
        << originResponseSamples << "," << candidateExpiredRejections << ","
        << candidateNonSymmetricRejections << "," << totalDzarTargetedRequests << ","
        << totalDzarFallbacks << "," << totalDzarNoCandidateFallbacks << ","
        << totalDzarGraceTimeoutFallbacks << "," << totalDzarTargetedResponses << ","
        << (p.nativeZcdi ? 1 : 0)
        << "," << totalNativeZcdiReceived << ","
        << convergence.oneCoordinator << ","
        << convergence.noCoordinator << ","
        << convergence.multipleCoordinators << "," << totalInjectedFailures << ","
        << (e11.firstRecoveryAt >= 0 ? (e11.firstRecoveryAt - e11.injectedAt) * 1000.0 : -1.0) << ","
        << totalMeasuredUdpControlAppBytes << ","
        << totalMeasuredUdpControlDatagrams << ","
        << bps(totalMeasuredUdpControlAppBytes) << ","
        << p.cacheSize << "," << p.requestRate << "," << p.catalogSize << "," << p.zipfBeta << ","
        << (p.prioritizeHolderAdvertisements ? 1 : 0) << "," << (p.temporalZcdiAggregation ? 1 : 0) << ","
        << evictions << "," << diffLru << "," << candidates << "," << positive << "," << minTies << ","
        << (p.singleResponder ? 1 : 0) << "," << (p.packetCooperation ? 1 : 0) << ","
        << (p.linkAwareDzar ? 1 : 0) << "," << (p.oneHopLfu ? 1 : 0) << ","
        << p.zcdiVariant << "," << p.dzarGraceMs << "," << (p.adaptiveDzarGrace ? 1 : 0) << "\n";

    if (p.experiment.find("E24_") == 0 || p.experiment.find("E26_") == 0 || p.experiment.find("E31_") == 0) {
        std::cout << "[E24_DIAG] " << p.experiment << " seed=" << p.seed
                  << " evictions=" << evictions << " diffLru=" << diffLru
                  << " candidates=" << candidates << " positive=" << positive << " minTies=" << minTies
                  << " zhr=" << std::setprecision(10) << zhr*100.0 << " latencyMs=" << meanLat << "\n";
    }
    // Console summary
    std::cout << "[RESULT] " << p.experiment
              << " policy=" << p.policy << " mobility=" << p.mobility
              << "\n  ZHR=" << std::setprecision(2) << (zhr*100.0) << "%"
              << " Latency=" << std::setprecision(1) << meanLat << "ms"
              << " ZCDI_payload=" << std::setprecision(1) << zcdiPayBps << "B/s"
              << " Total_OH=" << std::setprecision(1) << totalOhBps << "B/s"
              << " ZC_fail=" << totalZcFailures
              << " Recovery=" << std::setprecision(1) << recoveryTimeMs << "ms"
              << "\n";
}

// ============================================================
// Core simulation runner (used by all experiments)
// ============================================================
void RunSimulation(const SimParams& p, std::ofstream& csv) {
    // ns-3.40 API: RngSeedManager, not the legacy SeedManager alias.
    // A fixed master seed and independent run index permit reproducible
    // multi-seed comparisons across policies.
    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(p.seed);

    // Create nodes
    NodeContainer nodes;
    nodes.Create(p.nNodes);

    // Setup network
    NetDeviceContainer devices = SetupWifi(nodes, p);
    SetupRWPMobility(nodes, p);
    Ipv4InterfaceContainer interfaces = SetupOlsr(nodes, devices, p);

    // Install MZCC applications
    auto apps = InstallMzccApps(nodes, interfaces, p);

    // Flow monitor for additional network statistics
    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> flowMonitor = flowHelper.InstallAll();

    // Sample coordinator states after warmup. Each sample contributes
    // one observation per logical zone; no-zone/partition results are
    // retained instead of being silently treated as convergence.
    ZcConvergenceSamples convergence;
    Simulator::Schedule(Seconds(p.warmupTime), &SampleZcConvergence,
                        &apps, p.nodesPerZone, p.nZones,
                        Seconds(p.helloInterval), &convergence);

    E11Observation e11;
    std::ofstream recoveryTrace;
    if (p.experiment.rfind("E11", 0) == 0) {
        recoveryTrace.open(p.outputDir + "/" + p.experiment + "_seed" +
                           std::to_string(p.seed) + "_recovery.csv");
        NS_ABORT_MSG_IF(!recoveryTrace.is_open(), "Cannot open E11 recovery trace");
        recoveryTrace << "time_s,zone,leader_count,unique_leader,failed_node,failed_zone,requests,hits,udp_responses,timeouts\n";
        if (p.zcFailureTime >= p.warmupTime && p.zcFailureTime < p.simTime)
            Simulator::Schedule(Seconds(p.zcFailureTime), &InjectOneZc,
                                &apps, p.nodesPerZone, p.nZones, &e11);
        Simulator::Schedule(Seconds(p.warmupTime), &TraceE11,
                            &apps, p.nodesPerZone, p.nZones, &e11, &recoveryTrace);
    }

    // Run simulation
    Simulator::Stop(Seconds(p.simTime));
    Simulator::Run();

    // Packet-mode acceptance evidence: preserve real FlowMonitor packet
    // counters and loss/drop information alongside each single-seed CSV.
    // This trace is independent of the application's estimated MAC overhead.
    if (p.packetMode) {
        flowMonitor->CheckForLostPackets();
        const std::string traceFile =
            p.outputDir + "/" + p.experiment
            + "_seed" + std::to_string(p.seed)
            + "_" + p.mobility + "_" + p.policy + "_packet.flowmon.xml";
        flowMonitor->SerializeToXmlFile(traceFile, true, true);
        NS_LOG_INFO("FlowMonitor trace: " << traceFile);
    }

    // Finalize statistics
    for (auto& app : apps) {
        app->FinalizeStats(p.simTime);
    }

    // Write results
    WriteResults(csv, p, apps, convergence, e11);

    Simulator::Destroy();
}

// ============================================================
// E1 — OLSR Baseline (no caching)
// ============================================================
void RunE1(SimParams p, std::ofstream& csv) {
    p.policy = "LRU"; // LRU but no cooperative features
    p.alpha = 0.0;
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E1 OLSR Baseline seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E2 — LRU Baseline
// ============================================================
void RunE2(SimParams p, std::ofstream& csv) {
    p.policy = "LRU";
    p.alpha = 0.0;
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E2 LRU Baseline seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E3 — LFU Baseline
// ============================================================
void RunE3(SimParams p, std::ofstream& csv) {
    p.policy = "LFU";
    p.alpha = 0.0;
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E3 LFU Baseline seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E4 — Discovery Baseline (CacheData/CachePath [4,5])
// Parameters fully specified (addressing MA-4):
//   Protocol: CacheData + CachePath (Yin & Cao, 2006)
//   Query type: Flooding with TTL=5
//   Query rate: synchronized with request rate (0.5 req/s/node)
//   TTL: 5 hops
//   Timeout: 2s (= T_HELLO)
//   Packet size (query): 68 bytes (4B type + 4B objectId + 4B ttl + 56B header)
//   Routing: OLSR (RFC 3626) — same as MZCC
// ============================================================
void RunE4(SimParams p, std::ofstream& csv) {
    p.policy = "Discovery";
    p.alpha = 0.0;
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E4 Discovery Baseline seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E5 — MZCC(LRU) Main Experiment
// ============================================================
void RunE5(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E5 MZCC(LRU) seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E6 — MZCC(LFU) Policy Agnosticism
// ============================================================
void RunE6(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LFU";
    p.alpha = 0.4;
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E6 MZCC(LFU) seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E7 — Mobility Sensitivity (speed sweep)
// ============================================================
void RunE7(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    // Speed ranges: [0.5,1], [1,2], [2,4], [4,8], [8,12], [12,16], [16,20]
    std::vector<std::pair<double,double>> speedRanges = {
        {0.5,1.0}, {1.0,2.0}, {2.0,4.0}, {4.0,8.0},
        {8.0,12.0}, {12.0,16.0}, {16.0,20.0}
    };
    for (auto& sr : speedRanges) {
        SimParams sp = p;
        sp.speedMin = sr.first;
        sp.speedMax = sr.second;
        sp.pauseMin = (sr.second > 8.0) ? 2.0 : 10.0;
        sp.pauseMax = (sr.second > 8.0) ? 20.0 : 60.0;
        sp.mobility = "custom_" + std::to_string((int)sr.first)
                      + "_" + std::to_string((int)sr.second);
        NS_LOG_INFO("=== E7 Mobility seed=" << p.seed
                    << " speed=[" << sr.first << "," << sr.second << "] ===");
        RunSimulation(sp, csv);
    }
}

// ============================================================
// E8 — Alpha Sensitivity
// ============================================================
void RunE8(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.mobility = "S1";
    ApplyMobilityPreset(p);

    std::vector<double> alphas = {0.0, 0.1, 0.2, 0.3, 0.4, 0.5,
                                   0.6, 0.7, 0.8, 0.9, 1.0};
    for (double a : alphas) {
        SimParams sp = p;
        sp.alpha = a;
        NS_LOG_INFO("=== E8 Alpha=" << a << " seed=" << p.seed << " ===");
        RunSimulation(sp, csv);
    }
}

// ============================================================
// E9 — W (Sliding Window) Sensitivity
// Addresses MA-3: W fully specified as 30s default,
// and sensitivity range validated here.
// ============================================================
void RunE9(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    p.mobility = "S2";
    ApplyMobilityPreset(p);

    // W values: from 1×T_HELLO to 60×T_HELLO
    std::vector<double> wValues = {
        2.0,   // 1×T_HELLO
        4.0,   // 2×T_HELLO
        10.0,  // 5×T_HELLO
        20.0,  // 10×T_HELLO
        30.0,  // 15×T_HELLO (default)
        60.0,  // 30×T_HELLO
        120.0  // 60×T_HELLO
    };
    for (double w : wValues) {
        SimParams sp = p;
        sp.W = w;
        NS_LOG_INFO("=== E9 W=" << w << "s seed=" << p.seed << " ===");
        RunSimulation(sp, csv);
    }
}

// ============================================================
// E10 — K (Top-K) Sensitivity
// ============================================================
void RunE10(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    p.mobility = "S2";
    ApplyMobilityPreset(p);

    std::vector<uint32_t> kValues = {1, 3, 5, 10, 20, 50};
    for (uint32_t k : kValues) {
        SimParams sp = p;
        sp.K = k;
        NS_LOG_INFO("=== E10 K=" << k << " seed=" << p.seed << " ===");
        RunSimulation(sp, csv);
    }
}

// ============================================================
// E11 — ZC Failure and Recovery
// ============================================================
void RunE11(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    p.mobility = "S2";
    ApplyMobilityPreset(p);
    p.simTime = std::max(p.simTime, 720.0);  // At least 120s observation after t=600
    p.warmupTime = 60.0;

    // Failure scenarios
    std::vector<double> failureTimes = {-1.0, 300.0, 450.0, 600.0};
    std::vector<std::string> scenarioNames = {"E11A_NoFail","E11B_t300",
                                               "E11C_t450","E11D_t600"};

    for (size_t i = 0; i < failureTimes.size(); ++i) {
        SimParams sp = p;
        sp.experiment = scenarioNames[i];
        sp.zcFailureTime = failureTimes[i];
        NS_LOG_INFO("=== E11 " << scenarioNames[i]
                    << " failure_t=" << failureTimes[i]
                    << " seed=" << p.seed << " ===");
        RunSimulation(sp, csv);
    }
}

// ============================================================
// E12 — Scalability (N sweep, validates Corollary 2)
// Expected result: per-node MZCC overhead FLAT in N
// ============================================================
void RunE12(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    p.mobility = "S2";

    std::vector<uint32_t> nodesCounts = {20, 30, 50, 75, 100, 150};
    for (uint32_t N : nodesCounts) {
        SimParams sp = p;
        sp.nNodes = N;
        sp.nodesPerZone = N / sp.nZones;
        // Scale area proportionally to maintain constant density
        double scaleFactor = std::sqrt((double)N / 50.0);
        sp.areaX = 1000.0 * scaleFactor;
        sp.areaY = 1000.0 * scaleFactor;
        ApplyMobilityPreset(sp);
        NS_LOG_INFO("=== E12 N=" << N << " area="
                    << sp.areaX << "x" << sp.areaY
                    << " seed=" << p.seed << " ===");
        RunSimulation(sp, csv);
    }
}

// ============================================================
// E13 — Zipf β and Zone Count K Sensitivity
// ============================================================
void RunE13(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_LRU";
    p.alpha = 0.4;
    p.mobility = "S2";
    ApplyMobilityPreset(p);

    std::vector<double> betaVals = {0.6, 0.8, 1.0, 1.2};
    std::vector<uint32_t> kZones = {3, 5, 10};

    for (double beta : betaVals) {
        for (uint32_t kz : kZones) {
            // Skip non-default combinations to keep experiment tractable
            if (beta != 0.8 && kz != 5) continue;
            if (kz != 5 && beta != 0.8) continue;

            SimParams sp = p;
            sp.zipfBeta = beta;
            sp.nZones = kz;
            sp.nodesPerZone = sp.nNodes / kz;
            NS_LOG_INFO("=== E13 beta=" << beta << " Kzones=" << kz
                        << " seed=" << p.seed << " ===");
            RunSimulation(sp, csv);
        }
    }
}

// ============================================================
// E14 — CacheData Cooperative Baseline (Yin & Cao, 2006)
// Nodes cache data objects that transit through them (LRU eviction).
// Overhead: identical to native OLSR (no additional control messages).
// ============================================================
void RunE14(SimParams p, std::ofstream& csv) {
    p.policy   = "CACHE_DATA";
    p.alpha    = 0.0;
    p.experiment = "E14_CacheData";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E14 CacheData seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E15 — CachePath Cooperative Baseline (Yin & Cao, 2006)
// Nodes cache path pointers to content holders.
// Overhead: +4 B per forwarded request (pointer record), TTL=W.
// ============================================================
void RunE15(SimParams p, std::ofstream& csv) {
    p.policy   = "CACHE_PATH";
    p.alpha    = 0.0;
    p.experiment = "E15_CachePath";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E15 CachePath seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E16 — HybridCache Cooperative Baseline (Yin & Cao, 2006)
// Combines CacheData (data in transit) + CachePath (path pointers).
// Expected best performance among non-MZCC cooperative baselines.
// ============================================================
void RunE16(SimParams p, std::ofstream& csv) {
    p.policy   = "HYBRID_CACHE";
    p.alpha    = 0.0;
    p.experiment = "E16_HybridCache";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E16 HybridCache seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E17 — ZC Baseline (Tang et al., MobiCom 2005)
// Before server fetch, query all 1-hop neighbors.
// Overhead: nz × 20 B per miss (unicast zone queries).
// ============================================================
void RunE17(SimParams p, std::ofstream& csv) {
    p.policy   = "ZC_BASELINE";
    p.alpha    = 0.0;
    p.experiment = "E17_ZCBaseline";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E17 ZCBaseline seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// E18 — MZCC-1H: MZCC without Zone Coordinator (ablation)
// Each node broadcasts its own Top-K ZCDI directly to neighbors.
// No ZC election, no aggregation, no single point of failure.
// Hypothesis: performance ≈ MZCC with higher resilience.
// ============================================================
void RunE18(SimParams p, std::ofstream& csv) {
    p.policy   = "MZCC_1H";
    p.alpha    = 0.4;
    p.experiment = "E18_MZCC1H";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E18 MZCC-1H seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// E19 — DZAR: targeted holder lookup with bounded Discovery fallback.
void RunE19(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_DZAR";
    p.alpha = 0.4;
    p.experiment = "E19_MZCC_DZAR";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E19 MZCC-DZAR seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// E20 — DZAR-V2: retain late targeted responders and use a longer grace period.
void RunE20(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_DZAR";
    p.alpha = 0.4;
    p.experiment = "E20_MZCC_DZAR_V2";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E20 MZCC-DZAR-V2 seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// E21 — DZAR-V2 diagnostic: distinguish absent-holder fallback from timeout fallback.
void RunE21(SimParams p, std::ofstream& csv) {
    p.policy = "MZCC_DZAR";
    p.alpha = 0.4;
    p.experiment = "E21_MZCC_DZAR_DIAGNOSTIC";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E21 MZCC-DZAR diagnostic seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// E22 — Link-aware DZAR: target only a fresh ZCDI holder that OLSR
// currently reports as a symmetric one-hop neighbor. Otherwise use Discovery.
void RunE32(SimParams p, std::ofstream& csv) {
    NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi,
                    "E32 requires packet mode and native OLSR HELLO/ZCDI");
    p.policy = "MZCC_DZAR";
    p.linkAwareDzar = true;
    p.alpha = 0.4;
    p.experiment = "E32_MZCC_DZAR_LINK_AWARE";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E32 link-aware DZAR seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// E36 — Receiver-side temporal aggregation of successive native HELLO/ZCDI updates.
void RunE36(SimParams p, std::ofstream& csv) {
    NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi,
                    "E36 requires packet mode and native OLSR HELLO/ZCDI");
    p.policy = "MZCC_DZAR";
    p.linkAwareDzar = true;
    p.zcdiVariant = 2; // expose normalized per-neighbor ZCDI demand scores to both matched modes
    p.alpha = 0.4;
    p.experiment = p.temporalZcdiAggregation
        ? "E36_TEMPORAL_AGGREGATION" : "E36_LATEST_SNAPSHOT_CONTROL";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E36 receiver mode="
                << (p.temporalZcdiAggregation ? "TEMPORAL" : "LATEST")
                << " seed=" << p.seed << " mobility=" << p.mobility
                << " adaptiveGrace=" << p.adaptiveDzarGrace << " ===");
    RunSimulation(p, csv);
}

// E36-B — Stress test with a deliberately constrained cache and higher request pressure.
void RunE36B(SimParams p, std::ofstream& csv) {
    NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi,
                    "E36-B requires packet mode and native OLSR HELLO/ZCDI");
    p.policy = "MZCC_DZAR";
    p.linkAwareDzar = true;
    p.zcdiVariant = 2;
    p.alpha = 0.4;
    p.experiment = p.temporalZcdiAggregation
        ? "E36B_TEMPORAL_AGGREGATION" : "E36B_LATEST_SNAPSHOT_CONTROL";
    ApplyMobilityPreset(p);
    NS_ABORT_MSG_IF(p.cacheSize > 10 || p.requestRate < 1.0,
                    "E36-B stress profile requires cacheSize<=10 and requestRate>=1.0");
    NS_LOG_INFO("=== E36-B stress receiver mode="
                << (p.temporalZcdiAggregation ? "TEMPORAL" : "LATEST")
                << " seed=" << p.seed << " mobility=" << p.mobility
                << " cacheSize=" << p.cacheSize
                << " requestRate=" << p.requestRate
                << " adaptiveGrace=" << p.adaptiveDzarGrace << " ===");
    RunSimulation(p, csv);
}

// E37 — Isolate the effect of prioritizing locally held objects in HELLO Top-K.
void RunE37(SimParams p, std::ofstream& csv) {
    NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi,
                    "E37 requires packet mode and native OLSR HELLO/ZCDI");
    p.policy = "MZCC_DZAR";
    p.linkAwareDzar = true;
    p.temporalZcdiAggregation = false; // isolate holder-advertisement ordering
    p.zcdiVariant = 2;
    p.alpha = 0.4;
    p.experiment = p.prioritizeHolderAdvertisements
        ? "E37_HOLDER_PRIORITY" : "E37_BASELINE";
    ApplyMobilityPreset(p);
    NS_ABORT_MSG_IF(p.cacheSize > 10 || p.requestRate < 1.0 || p.K < p.cacheSize,
                    "E37 requires cacheSize<=10, requestRate>=1.0 and K>=cacheSize");
    NS_LOG_INFO("=== E37 holder-advertisement mode="
                << (p.prioritizeHolderAdvertisements ? "HOLDER_PRIORITY" : "BASELINE")
                << " seed=" << p.seed << " mobility=" << p.mobility
                << " cacheSize=" << p.cacheSize << " K=" << p.K
                << " requestRate=" << p.requestRate
                << " adaptiveGrace=" << p.adaptiveDzarGrace << " ===");
    RunSimulation(p, csv);
}

// E34 — Adaptive DZAR grace: local EWMA of targeted-response RTT,
// bounded to 100–250 ms; startup estimate reproduces the E33 150 ms candidate.
void RunE34(SimParams p, std::ofstream& csv) {
    NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi,
                    "E34 requires packet mode and native OLSR HELLO/ZCDI");
    p.policy = "MZCC_DZAR";
    p.linkAwareDzar = true;
    p.adaptiveDzarGrace = true;
    p.dzarGraceMs = 150; // startup fallback; EWMA controls subsequent requests
    p.alpha = 0.4;
    p.experiment = "E34_MZCC_DZAR_ADAPTIVE_GRACE";
    ApplyMobilityPreset(p);
    NS_LOG_INFO("=== E34 adaptive DZAR grace seed=" << p.seed
                << " mobility=" << p.mobility << " ===");
    RunSimulation(p, csv);
}

// ============================================================
// ALL_COOP — Run all 5 cooperative baselines + MZCC variants
// Produces the full comparison table for the paper.
// ============================================================
void RunAllCoop(SimParams p, std::ofstream& csv) {
    NS_LOG_INFO("=== ALL_COOP: Running E2,E4..E6,E14..E18 ===");
    // Non-cooperative baselines
    { SimParams sp=p; sp.experiment="E2_LRU";   RunE2(sp, csv); }
    { SimParams sp=p; sp.experiment="E4_Disc";  RunE4(sp, csv); }
    // MZCC variants
    { SimParams sp=p; sp.experiment="E5_MZCC";  RunE5(sp, csv); }
    { SimParams sp=p; sp.experiment="E6_MZCCF"; RunE6(sp, csv); }
    // Cooperative baselines
    RunE14(p, csv);
    RunE15(p, csv);
    RunE16(p, csv);
    RunE17(p, csv);
    // MZCC-1H ablation
    RunE18(p, csv);
}

// ============================================================
// Main entry point
// ============================================================
int main(int argc, char* argv[]) {
    LogComponentEnable("MzccSimulation", LOG_LEVEL_INFO);

    SimParams p;
    std::string expList = "";  // Comma-separated list of experiments

    CommandLine cmd(__FILE__);
    cmd.AddValue("experiment",  "Experiment ID or comma-list (E1..E13,ALL)", p.experiment);
    cmd.AddValue("seed",        "Random seed", p.seed);
    cmd.AddValue("nNodes",      "Number of nodes", p.nNodes);
    cmd.AddValue("mobility",    "Mobility scenario (S1/S2/S3)", p.mobility);
    cmd.AddValue("policy",      "Caching policy", p.policy);
    cmd.AddValue("simTime",     "Simulation time (s)", p.simTime);
    cmd.AddValue("warmup",      "Warmup time (s)", p.warmupTime);
    cmd.AddValue("oneHopLfu", "Use LFU local score in MZCC_1H", p.oneHopLfu);
    cmd.AddValue("packetCooperation", "Enable peer packet lookup and serving", p.packetCooperation);
    cmd.AddValue("zcdiVariant", "0 legacy, 1 tie correction, 2 frequency, 3 frequency + copy penalty", p.zcdiVariant);
    cmd.AddValue("alpha",       "MZCC alpha", p.alpha);
    cmd.AddValue("W",           "MZCC sliding window W (s)", p.W);
    cmd.AddValue("K",           "MZCC Top-K", p.K);
    cmd.AddValue("theta",       "ZC hysteresis", p.theta);
    cmd.AddValue("zipfBeta",    "Zipf exponent beta", p.zipfBeta);
    cmd.AddValue("requestRate", "Request rate (req/s/node)", p.requestRate);
    cmd.AddValue("phyDataRate", "802.11b data and control mode", p.phyDataRate);
    cmd.AddValue("objectSizeKB", "Object payload size in KiB", p.objectSizeKB);
    cmd.AddValue("segmentBytes", "UDP segment payload bytes (0=original datagram)", p.segmentBytes);
    cmd.AddValue("singleResponder", "Select one cache via offer/grant before content transfer", p.singleResponder);
    cmd.AddValue("packetMode", "Use UDP content request/response and RTT (0 or 1)", p.packetMode);
    cmd.AddValue("nativeZcdi", "Carry binary ZCDI in patched OLSR HELLO (0 or 1)", p.nativeZcdi);
    cmd.AddValue("linkAwareDzar", "Require current symmetric OLSR neighbor for DZAR target selection (0 or 1)", p.linkAwareDzar);
    cmd.AddValue("dzarGraceMs", "DZAR targeted-response grace period before discovery fallback (ms; 50..1000)", p.dzarGraceMs);
    cmd.AddValue("adaptiveDzarGrace", "Use local EWMA-based adaptive DZAR grace (0 or 1)", p.adaptiveDzarGrace);
    cmd.AddValue("temporalZcdiAggregation", "Process all queued HELLO ZCDI updates with per-neighbor temporal EWMA (0 or 1)", p.temporalZcdiAggregation);
     cmd.AddValue("prioritizeHolderAdvertisements", "E37: prioritize locally held cache objects in advertised Top-K (0 or 1)", p.prioritizeHolderAdvertisements);
    cmd.AddValue("catalogSize", "Content catalog size", p.catalogSize);
    cmd.AddValue("cacheSize",   "Cache size per node", p.cacheSize);
    cmd.AddValue("zcFailure",   "ZC failure time (s), -1=none", p.zcFailureTime);
    cmd.AddValue("outputDir",   "Output directory", p.outputDir);
    cmd.AddValue("expList",     "Experiments to run (comma-sep)", expList);
    cmd.Parse(argc, argv);

    if (p.nNodes == 0 || p.nZones == 0 || p.nodesPerZone == 0 ||
        p.nZones > p.nNodes || p.catalogSize == 0 || p.cacheSize == 0 ||
        p.cacheSize > p.catalogSize || p.K == 0 || p.simTime <= p.warmupTime ||
        p.requestRate <= 0.0 || p.helloInterval <= 0.0 ||
        p.objectSizeKB < 1.0/1024.0 || p.objectSizeKB > 32.0 || p.segmentBytes > 1200 ||
        p.dzarGraceMs < 50 || p.dzarGraceMs > 1000 ||
        (p.packetMode && p.nNodes < 2) ||
        (p.nativeZcdi && (p.K > 50 || p.nNodes >= 65535 || p.nZones >= 65535))) {
        std::cerr << "ERROR: invalid simulation parameters" << std::endl;
        return 2;
    }
    if (p.packetMode) {
        std::cerr << "WARNING: packet-backed UDP content transport; "
                  << (p.nativeZcdi ? "binary ZCDI carried in patched native OLSR HELLO; "
                                   : "ZCDI beacon carried in separate UDP; ")
                  << "control overhead partly estimated, election and "
                  << "end-to-end scientific validation still pending."
                  << std::endl;
    } else {
        std::cerr << "WARNING: MZCC exploratory oracle mode; neighbor lookups "
                  << "and delays are synthetic; not protocol validation." << std::endl;
    }

    // Apply mobility preset
    if (!expList.empty()) {
        // Parse experiment list
    } else {
        ApplyMobilityPreset(p);
    }

    // Resolve the single-experiment policy BEFORE constructing its CSV
    // filename. Previously an E2/E3 run inherited the default MZCC_LRU
    // label even though RunE2/RunE3 used LRU/LFU internally, causing
    // mislabeled or missing output files in multi-seed campaigns.
    if (p.experiment == "E2") p.policy = "LRU";
    else if (p.experiment == "E3") p.policy = "LFU";
    else if (p.experiment == "E5") p.policy = "MZCC_LRU";
    else if (p.experiment == "E6") p.policy = "MZCC_LFU";

    // Create output directory
    std::filesystem::create_directories(p.outputDir);

    // Open CSV file
    std::string csvPath = p.outputDir + "/" + p.experiment
                         + "_seed" + std::to_string(p.seed)
                         + "_" + p.mobility
                         + "_" + p.policy
                         + (p.packetMode ? "_packet" : "_oracle") + ".csv";
    std::ofstream csvFile(csvPath);
    if (!csvFile.is_open()) {
        std::cerr << "ERROR: Cannot open output file: " << csvPath << std::endl;
        return 1;
    }
    WriteHeader(csvFile);

    // Print full parameter set for reproducibility
    std::cout << "=== MZCC Simulation Parameters ===" << std::endl;
    std::cout << "Experiment: " << p.experiment << std::endl;
    std::cout << "Seed: " << p.seed << std::endl;
    std::cout << "Nodes: " << p.nNodes << std::endl;
    std::cout << "Mobility: " << p.mobility
              << " speed=[" << p.speedMin << "," << p.speedMax << "] m/s"
              << " pause=[" << p.pauseMin << "," << p.pauseMax << "] s" << std::endl;
    std::cout << "Policy: " << p.policy << " alpha=" << p.alpha
              << " W=" << p.W << "s K=" << p.K << " theta=" << p.theta << std::endl;
    std::cout << "Cache: C=" << p.cacheSize << " P=" << p.catalogSize
              << " beta=" << p.zipfBeta
              << " req_rate=" << p.requestRate << " req/s/node" << std::endl;
    std::cout << "OLSR: T_HELLO=" << p.helloInterval
              << "s TC=" << p.tcInterval
              << "s Hold=" << p.holdTime << "s" << std::endl;
    std::cout << "PHY: " << p.phyStandard
              << " Tx=" << p.txPowerDbm << "dBm"
              << " Propagation=" << p.propagationModel << std::endl;
    std::cout << "Simulation: " << p.simTime << "s total, "
              << p.warmupTime << "s warmup" << std::endl;
    std::cout << "Output: " << csvPath << std::endl;
    std::cout << "===================================" << std::endl;

    // Dispatch experiment
    std::string exp = p.experiment;
    if      (exp == "E1")       RunE1(p, csvFile);
    else if (exp == "E2")       RunE2(p, csvFile);
    else if (exp == "E3")       RunE3(p, csvFile);
    else if (exp == "E4")       RunE4(p, csvFile);
    else if (exp == "E5")       RunE5(p, csvFile);
    else if (exp == "E6")       RunE6(p, csvFile);
    else if (exp == "E7")       RunE7(p, csvFile);
    else if (exp == "E8")       RunE8(p, csvFile);
    else if (exp == "E9")       RunE9(p, csvFile);
    else if (exp == "E10")      RunE10(p, csvFile);
    else if (exp == "E11")      RunE11(p, csvFile);
    else if (exp == "E12")      RunE12(p, csvFile);
    else if (exp == "E13")      RunE13(p, csvFile);
    // C2: New cooperative baseline experiments
    else if (exp == "E14")      RunE14(p, csvFile);
    else if (exp == "E15")      RunE15(p, csvFile);
    else if (exp == "E16")      RunE16(p, csvFile);
    else if (exp == "E17")      RunE17(p, csvFile);
    else if (exp == "E18")      RunE18(p, csvFile);
    else if (exp == "E19")      RunE19(p, csvFile);
    else if (exp == "E20")      RunE20(p, csvFile);
    else if (exp == "E21")      RunE21(p, csvFile);
    else if (exp == "E32")      RunE32(p, csvFile);
    else if (exp == "E34")      RunE34(p, csvFile);
    else if (exp == "E36")      RunE36(p, csvFile);
    else if (exp == "E36B")     RunE36B(p, csvFile);
    else if (exp == "E37")      RunE37(p, csvFile);
    else if (exp == "E31") {
        NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi, "E31 requires packet mode and native ZCDI");
        p.policy = "MZCC_1H";
        p.adaptiveDegree = 0;
        p.zcdiVariant = 0;
        p.experiment = "E31_" + std::string(p.oneHopLfu ? "lfu" : "lru") +
            "_coop" + std::to_string(p.packetCooperation) + "_a" + std::to_string(static_cast<int>(p.alpha * 100 + 0.5));
        ApplyMobilityPreset(p);
        RunSimulation(p, csvFile);
    }
    else if (exp == "E39_TR" || exp == "E39_1H") {
        NS_ABORT_MSG_IF(!p.packetMode || !p.nativeZcdi,
                        "E39 requires packet mode and native OLSR HELLO/ZCDI");
        // Matched architecture comparison:
        // TR is the legacy coordinator-based MZCC_LRU policy;
        // 1H is the fully distributed MZCC_1H policy.
        const bool oneHop = (exp == "E39_1H");
        p.policy = oneHop ? "MZCC_1H" : "MZCC_LRU";
        p.adaptiveDegree = 0;
        p.zcdiVariant = 0;
        p.oneHopLfu = false;
        p.packetCooperation = true;
        p.singleResponder = true;
        p.linkAwareDzar = false;
        p.adaptiveDzarGrace = false;
        p.temporalZcdiAggregation = false;
        p.prioritizeHolderAdvertisements = false;
        p.experiment = oneHop ? "E39_MZCC_1H" : "E39_MZCC_TR";
        ApplyMobilityPreset(p);
        RunSimulation(p, csvFile);
    }
    else if (exp == "E26") {
        NS_ABORT_MSG_IF(p.zcdiVariant > 3 || !p.nativeZcdi || p.K > 50, "E26 requires native ZCDI, variant 0..3 and K <= 50");
        p.policy = "MZCC_1H";
        p.adaptiveDegree = 0;
        p.experiment = "E26_v" + std::to_string(p.zcdiVariant) + "_a" + std::to_string(static_cast<int>(p.alpha * 100 + 0.5)) + "_k" + std::to_string(p.K);
        ApplyMobilityPreset(p);
        RunSimulation(p, csvFile);
    }
    else if (exp == "E24") {
        NS_ABORT_MSG_IF(p.zcdiVariant > 3 || !p.nativeZcdi, "E24 requires native ZCDI and variant 0..3");
        p.policy = "MZCC_1H";
        p.adaptiveDegree = 0;
        p.experiment = "E24_v" + std::to_string(p.zcdiVariant) + "_a" + std::to_string(static_cast<int>(p.alpha * 100 + 0.5));
        ApplyMobilityPreset(p);
        RunSimulation(p, csvFile);
    }
    else if (exp == "E23") {
        p.policy = "MZCC_1H";
        p.adaptiveDegree = 0;
        p.experiment = "E23_alpha_" + std::to_string(static_cast<int>(p.alpha * 100 + 0.5));
        ApplyMobilityPreset(p);
        RunSimulation(p, csvFile);
    }
    else if (exp == "E22") {
        p.policy = "MZCC_1H";
        ApplyMobilityPreset(p);
        for (double a : {0.2, 0.4, 0.6, 0.8}) {
            SimParams sp = p;
            sp.alpha = a;
            sp.adaptiveDegree = 0;
            sp.experiment = "E22_fixed_" + std::to_string(static_cast<int>(a * 10 + 0.5));
            RunSimulation(sp, csvFile);
        }
        for (uint32_t mode : {1u, 2u}) {
            SimParams sp = p;
            sp.alpha = 0.4;
            sp.adaptiveDegree = mode;
            sp.experiment = mode == 1 ? "E22_AD_instant" : "E22_AD_smoothed";
            RunSimulation(sp, csvFile);
        }
    }
    else if (exp == "ALL_COOP") RunAllCoop(p, csvFile);
    else if (exp == "ALL") {
        for (std::string e : {"E1","E2","E3","E4","E5","E6","E12","E13"}) {
            SimParams sp = p; sp.experiment = e;
            if      (e == "E1")  RunE1(sp, csvFile);
            else if (e == "E2")  RunE2(sp, csvFile);
            else if (e == "E3")  RunE3(sp, csvFile);
            else if (e == "E4")  RunE4(sp, csvFile);
            else if (e == "E5")  RunE5(sp, csvFile);
            else if (e == "E6")  RunE6(sp, csvFile);
            else if (e == "E12") RunE12(sp, csvFile);
            else if (e == "E13") RunE13(sp, csvFile);
        }
    } else {
        NS_LOG_ERROR("Unknown experiment: " << exp
                     << ". Valid: E1..E18, ALL, ALL_COOP");
        return 1;
    }

    csvFile.close();
    std::cout << "Results written to: " << csvPath << std::endl;
    return 0;
}
