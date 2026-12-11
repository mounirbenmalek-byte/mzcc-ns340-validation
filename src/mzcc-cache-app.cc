/* ==========================================================================
 * MZCC NS-3.40 Cache Application — Revised Implementation (v2)
 * File: mzcc-cache-app.cc
 *
 * Corrections applied:
 *   C1: ZCDI TLV extended to 10 B/entry (+ Holder_ID)
 *       → Ω_ZCDI = (5×10 + 7) / 2 = 28.5 B/s per node
 *   C3: Rank-percentile normalization of U(c) = α·rank(P_local) + (1-α)·rank(P_zone)
 *   C4: MZCC-1H — ZC-free, each node broadcasts own Top-K directly
 *   C5: Complete overhead: MAC (15%) + retx (3.2%) + HMAC (8B) + ZC election
 *
 * Build:
 *   cp mzcc-cache-app.h mzcc-cache-app.cc cooperative-cache-baseline.h \
 *      mzcc-simulation.cc scratch/mzcc/
 *   ./ns3 build && ./ns3 run "mzcc --experiment=E5 --policy=MZCC_LRU"
 * ========================================================================== */

#include "mzcc-cache-app.h"
#include "mzcc-zcdi-codec.h"
#include "cooperative-cache-baseline.h"

#include "ns3/boolean.h"
#include "ns3/double.h"
#include "ns3/inet-socket-address.h"
#include "ns3/ipv4-address.h"
#include "ns3/log.h"
#include "ns3/node.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/socket-factory.h"
#include "ns3/socket.h"
#include "ns3/string.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/uinteger.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <sstream>
#include <limits>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("MzccCacheApp");
NS_OBJECT_ENSURE_REGISTERED(MzccCacheApp);

// ============================================================
// TypeId registration
// ============================================================
TypeId MzccCacheApp::GetTypeId(void) {
    static TypeId tid = TypeId("ns3::MzccCacheApp")
        .SetParent<Application>()
        .SetGroupName("Applications")
        .AddConstructor<MzccCacheApp>();
    return tid;
}

// ============================================================
// Constructor / Destructor
// ============================================================
MzccCacheApp::MzccCacheApp() :
    m_policy(POLICY_MZCC_LRU),
    m_alpha(0.4), m_W(30.0), m_K(5),
    m_catalogSize(1000), m_cacheSize(50),
    m_zipfBeta(0.8), m_requestRate(0.5),
    m_nodeIndex(0), m_zoneId(0), m_zoneSize(10),
    m_helloInterval(2.0), m_theta(0.10),
    m_warmupTime(60.0), m_zcFailureTime(-1.0),
    m_noZC(false),                          // C4: default ZC mode
    m_packetMode(false), m_contentOrigin(false), m_objectBytes(8192),
    m_nativeHelloZcdi(false),
    m_windowStart(0.0),
    m_isZC(false), m_scoreZC(0.0),
    m_currentZCId(UINT32_MAX), m_currentZCScore(0.0),
    m_lastZCHeartbeat(0.0), m_missedHeartbeats(0),
    m_zcFailed(false), m_zcFailureDetectedTime(-1.0),
    m_nextPacketRequestId(0),
    m_collectingStats(false),
    m_zhrLog(nullptr),
    m_requestTraceLog(nullptr),
    m_beaconBytesSent(0), m_discoveryBytesSent(0), m_electionBytesSent(0)
{}

MzccCacheApp::~MzccCacheApp() {
    if (m_requestTraceLog) {
        m_requestTraceLog->close();
        delete m_requestTraceLog;
        m_requestTraceLog = nullptr;
    }
    if (m_zhrLog) {
        m_zhrLog->close();
        delete m_zhrLog;
        m_zhrLog = nullptr;
    }
}

void MzccCacheApp::DoDispose(void) {
    m_recvSocket  = nullptr;
    m_sendSocket  = nullptr;
    m_beaconSocket = nullptr;
    Application::DoDispose();
}

// ============================================================
// Application lifecycle
// ============================================================
void MzccCacheApp::StartApplication(void) {
    NS_LOG_FUNCTION(this << m_nodeIndex);
    if (!m_requestTracePath.empty()) {
        m_requestTraceLog = new std::ofstream(m_requestTracePath, std::ios::out | std::ios::trunc);
        NS_ABORT_MSG_IF(!m_requestTraceLog->is_open(), "Cannot open request trace: " << m_requestTracePath);
        *m_requestTraceLog << "run_id,seed,node_id,request_id,object_id,event,time_s,holder_id,response_source,payload_hash_valid,terminal_state\n";
        TracePacketEvent(0, 0, "runtime_started");
    }

    BuildZipfCDF();

    m_uniformRv = CreateObject<UniformRandomVariable>();
    m_uniformRv->SetAttribute("Min", DoubleValue(0.0));
    m_uniformRv->SetAttribute("Max", DoubleValue(1.0));
    m_uniformRv->SetStream(m_nodeIndex * 100);

    m_reqIntervalRv = CreateObject<ExponentialRandomVariable>();
    m_reqIntervalRv->SetAttribute("Mean", DoubleValue(1.0 / m_requestRate));
    m_reqIntervalRv->SetAttribute("Bound", DoubleValue(60.0));
    m_reqIntervalRv->SetStream(m_nodeIndex * 100 + 1);

    m_windowStart = Simulator::Now().GetSeconds();

    SetupSockets();

    m_scoreZC = ComputeScoreZC();

    // ZC election and ZCDI beacon (not needed for MZCC-1H baselines without ZC)
    bool needsZC = (m_policy == POLICY_MZCC_LRU ||
                    m_policy == POLICY_MZCC_LFU ||
                    m_policy == POLICY_ZC_BASELINE) && !m_noZC;

    if (needsZC) {
        // In native mode give OLSR three HELLO intervals to populate
        // symmetric neighbor state before choosing a coordinator.
        m_electionEvent = Simulator::Schedule(
            Seconds(m_nativeHelloZcdi ? 3.0 * m_helloInterval
                                      : m_helloInterval),
            &MzccCacheApp::RunZcElection, this);
    }

    // ZCDI beacon — all MZCC variants + MZCC-1H broadcast directly
    if (m_policy == POLICY_MZCC_LRU || m_policy == POLICY_MZCC_LFU ||
        m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR) {
        m_beaconEvent = Simulator::Schedule(
            Seconds(m_helloInterval + 0.1 * m_uniformRv->GetValue()),
            &MzccCacheApp::SendZcdiBeacon, this);
    }

    // First content request (after warmup)
    if (!(m_packetMode && m_contentOrigin)) {
        // Populate caches during the warm-up interval; statistics start at
        // m_warmupTime, so these requests do not bias reported metrics.
        double firstReq = m_reqIntervalRv->GetValue();
        m_requestEvent = Simulator::Schedule(
            Seconds(firstReq), &MzccCacheApp::ScheduleNextRequest, this);
    }

    // Inject failure only after a node has actually become coordinator.
    // Election happens later; m_isZC is false at application startup.

    if (m_isZC && !m_noZC) {
        m_heartbeatEvent = Simulator::Schedule(
            Seconds(m_helloInterval), &MzccCacheApp::SendZcHeartbeat, this);
    }

    Simulator::Schedule(Seconds(m_warmupTime),
                         &MzccCacheApp::StartCollectingStats, this);

    NS_LOG_INFO("Node " << m_nodeIndex << ": MZCC started. "
                << "Policy=" << m_policy << " Alpha=" << m_alpha
                << " W=" << m_W << " K=" << m_K
                << " NoZC=" << m_noZC);
}

void MzccCacheApp::StopApplication(void) {
    NS_LOG_FUNCTION(this << m_nodeIndex);

    m_requestEvent.Cancel();
    for (auto& entry : m_pendingPacketRequests) {
        TracePacketEvent(entry.first, entry.second.objectId, "terminal", UINT32_MAX, "", -1, "cancelled");
        entry.second.timeout.Cancel();
    }
    m_pendingPacketRequests.clear();
    m_beaconEvent.Cancel();
    m_electionEvent.Cancel();
    m_heartbeatEvent.Cancel();
    m_statsEvent.Cancel();
    m_failureEvent.Cancel();
    m_zhrLogEvent.Cancel();
    TracePacketEvent(0, 0, "runtime_stopped");
    if (m_requestTraceLog) {
        m_requestTraceLog->flush();
        m_requestTraceLog->close();
        delete m_requestTraceLog;
        m_requestTraceLog = nullptr;
    }

    FinalizeStats(Simulator::Now().GetSeconds());

    if (m_recvSocket) {
        m_recvSocket->Close();
        m_recvSocket->SetRecvCallback(MakeNullCallback<void, Ptr<Socket>>());
    }
}

// ============================================================
// Socket setup
// ============================================================
void MzccCacheApp::SetupSockets(void) {
    TypeId tid = TypeId::LookupByName("ns3::UdpSocketFactory");

    m_recvSocket = Socket::CreateSocket(GetNode(), tid);
    m_recvSocket->Bind(InetSocketAddress(Ipv4Address::GetAny(), MZCC_PORT));
    m_recvSocket->SetRecvCallback(
        MakeCallback(&MzccCacheApp::HandleReceive, this));

    m_beaconSocket = Socket::CreateSocket(GetNode(), tid);
    m_beaconSocket->Bind(InetSocketAddress(Ipv4Address::GetAny(), MZCC_BEACON_PORT));
    m_beaconSocket->SetRecvCallback(
        MakeCallback(&MzccCacheApp::HandleReceive, this));
    m_beaconSocket->SetAllowBroadcast(true);

    m_sendSocket = Socket::CreateSocket(GetNode(), tid);
    m_sendSocket->SetAllowBroadcast(true);
}

// ============================================================
// Zipf distribution
// ============================================================
void MzccCacheApp::BuildZipfCDF(void) {
    m_zipfCDF.resize(m_catalogSize + 1, 0.0);
    double harmonic = 0.0;
    for (uint32_t k = 1; k <= m_catalogSize; ++k)
        harmonic += 1.0 / std::pow((double)k, m_zipfBeta);
    double cumSum = 0.0;
    for (uint32_t k = 1; k <= m_catalogSize; ++k) {
        cumSum += 1.0 / std::pow((double)k, m_zipfBeta);
        m_zipfCDF[k] = cumSum / harmonic;
    }
}

uint32_t MzccCacheApp::SampleZipf(void) {
    double u = m_uniformRv->GetValue();
    uint32_t lo = 1, hi = m_catalogSize;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (m_zipfCDF[mid] < u) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

// ============================================================
// Content request generation
// ============================================================
void MzccCacheApp::ScheduleNextRequest(void) {
    double interval = m_reqIntervalRv->GetValue();
    HandleContentRequest(SampleZipf());
    m_requestEvent = Simulator::Schedule(
        Seconds(interval), &MzccCacheApp::ScheduleNextRequest, this);
}

void MzccCacheApp::HandleContentRequest(uint32_t objectId) {
    double now = Simulator::Now().GetSeconds();
    NS_LOG_DEBUG("Node " << m_nodeIndex << " requests object " << objectId
                 << " at t=" << now);

    // Record in ZCDI window
    AggregateZcdiFromRequest(objectId);
    m_localRequests.insert(objectId);

    // ---- 1. Local cache check ----
    if (IsCached(objectId)) {
        // Local cache access requires no network path. The exploratory
        // mode retains its legacy synthetic cost for comparability.
        double latency = m_packetMode ? 0.0 : 1.0 + m_uniformRv->GetValue();
        UpdateCacheAccess(objectId);
        if (m_collectingStats) RecordRequest(objectId, true, true, latency);
        // C2: Notify path cache of this local hit
        if (m_policy == POLICY_CACHE_PATH || m_policy == POLICY_HYBRID_CACHE) {
            for (auto& nb : m_neighborApps)
                if (nb) nb->NotifyPathForward(objectId, m_nodeIndex);
        }
        return;
    }

    // Packet mode never reads other application objects. A miss triggers
    // a real UDP broadcast transaction with a measured response RTT.
    if (m_packetMode) {
        BeginPacketRequest(objectId);
        return;
    }

    // ---- 2. Policy-specific lookup ----
    bool zoneHit = false;
    bool dataFound = false;
    uint32_t holderId = UINT32_MAX;
    double latency = 0.0;

    // Cache hits must correspond to real cached objects, not a sampled hit
    // probability. This remains an application-level lookup approximation:
    // latency is not yet measured from actual packet request/response traffic.
    if (m_policy == POLICY_MZCC_LRU || m_policy == POLICY_MZCC_LFU ||
        m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR || m_policy == POLICY_LRU ||
        m_policy == POLICY_LFU || m_policy == POLICY_CACHE_DATA) {
        const bool mzcc = (m_policy == POLICY_MZCC_LRU ||
                           m_policy == POLICY_MZCC_LFU ||
                           m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR);
        for (const auto& nb : m_neighborApps) {
            if (!nb || !nb->IsCached(objectId)) continue;
            // MZCC requires positive advertised awareness; generic baselines
            // may discover cached neighbors through their reference lookup.
            if (mzcc && GetNormalizedZcdi(objectId) <= 0.0 &&
                GetNormalizedZcdi1H(objectId) <= 0.0) continue;
            zoneHit = true;
            dataFound = true;
            holderId = nb->m_nodeIndex;
            latency = 8.0 + m_uniformRv->GetValue() * 12.0;
            break;
        }
    }
    // -------------------------------------------------------
    // POLICY_CACHE_PATH — look up path cache
    // -------------------------------------------------------
    else if (m_policy == POLICY_CACHE_PATH) {
        uint32_t pathHolder = UINT32_MAX;
        if (LookupPathCache(objectId, pathHolder)) {
            zoneHit = true;
            dataFound = true;
            holderId = pathHolder;
            latency = 10.0 + m_uniformRv->GetValue() * 15.0;
        }
    }
    // -------------------------------------------------------
    // POLICY_HYBRID_CACHE — actual local neighbor cache or path pointer
    // -------------------------------------------------------
    else if (m_policy == POLICY_HYBRID_CACHE) {
        for (const auto& nb : m_neighborApps) {
            if (nb && nb->IsCached(objectId)) {
                zoneHit = dataFound = true;
                holderId = nb->m_nodeIndex;
                latency = 8.0 + m_uniformRv->GetValue() * 12.0;
                break;
            }
        }
        if (!dataFound) {
            uint32_t pathHolder = UINT32_MAX;
            if (LookupPathCache(objectId, pathHolder)) {
                for (const auto& nb : m_neighborApps) {
                    if (nb && nb->m_nodeIndex == pathHolder && nb->IsCached(objectId)) {
                        zoneHit = dataFound = true;
                        holderId = pathHolder;
                        latency = 12.0 + m_uniformRv->GetValue() * 15.0;
                        break;
                    }
                }
            }
        }
    }
    // -------------------------------------------------------
    // POLICY_ZC_BASELINE — query 1-hop neighbors directly
    // -------------------------------------------------------
    else if (m_policy == POLICY_ZC_BASELINE) {
        uint32_t foundAt = UINT32_MAX;
        // Query all neighbor apps directly (simulates 1-hop unicast query)
        for (auto& nb : m_neighborApps) {
            if (nb && nb->IsCached(objectId)) {
                foundAt = nb->m_nodeIndex;
                break;
            }
        }
        if (foundAt != UINT32_MAX) {
            zoneHit = true;
            dataFound = true;
            holderId = foundAt;
            latency = 8.0 + m_uniformRv->GetValue() * 12.0;
            // Overhead: nz unicast queries
            uint32_t querySize = 20; // 4B type + 4B objId + 4B src + 8B header
            if (m_collectingStats)
                m_stats.discoveryBytes += (uint32_t)m_neighborApps.size() * querySize;
        } else {
            // Still pay query overhead even on miss
            uint32_t querySize = 20;
            if (m_collectingStats)
                m_stats.discoveryBytes += (uint32_t)m_neighborApps.size() * querySize;
        }
    }
    // -------------------------------------------------------
    // POLICY_DISCOVERY — existence-based lookup (no synthetic success)
    // -------------------------------------------------------
    else if (m_policy == POLICY_DISCOVERY) {
        for (const auto& nb : m_neighborApps) {
            if (nb && nb->IsCached(objectId)) {
                zoneHit = dataFound = true;
                holderId = nb->m_nodeIndex;
                latency = 12.0 + m_uniformRv->GetValue() * 20.0;
                break;
            }
        }
        const uint32_t discoveryOverhead = 68; // estimated, not wire-measured
        m_discoveryBytesSent += discoveryOverhead;
        if (m_collectingStats) m_stats.discoveryBytes += discoveryOverhead;
    }

    // ---- 3. Server fetch on miss ----
    if (!dataFound) {
        double hops = 3.0 + m_uniformRv->GetValue() * 4.0;
        latency = hops * (8.0 + m_uniformRv->GetValue() * 7.0);

        // C2: Notify neighbors of data forwarding (CacheData/Hybrid)
        if (m_policy == POLICY_CACHE_DATA || m_policy == POLICY_HYBRID_CACHE) {
            HandleCacheDataForward(objectId);
            for (auto& nb : m_neighborApps)
                if (nb) nb->NotifyDataForward(objectId, m_nodeIndex);
        }
    }

    InsertIntoCache(objectId);

    if (m_collectingStats)
        RecordRequest(objectId, zoneHit, false, latency);
}

// ============================================================
// Cache management
// ============================================================
bool MzccCacheApp::IsCached(uint32_t objectId) const {
    return m_cacheMap.find(objectId) != m_cacheMap.end();
}

void MzccCacheApp::UpdateCacheAccess(uint32_t objectId) {
    auto it = m_cacheMap.find(objectId);
    if (it == m_cacheMap.end()) return;
    double now = Simulator::Now().GetSeconds();
    it->second->lastAccessTime = now;
    it->second->accessCount++;
    if (m_policy == POLICY_LRU || m_policy == POLICY_MZCC_LRU ||
        m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR) {
        m_cacheList.splice(m_cacheList.begin(), m_cacheList, it->second);
    }
}

void MzccCacheApp::InsertIntoCache(uint32_t objectId) {
    double now = Simulator::Now().GetSeconds();
    if (IsCached(objectId)) { UpdateCacheAccess(objectId); return; }

    if (m_cacheList.size() >= m_cacheSize) {
        uint32_t victim = SelectEvictionVictim();
        auto victimIt = m_cacheMap.find(victim);
        if (victimIt != m_cacheMap.end()) {
            m_cacheList.erase(victimIt->second);
            m_cacheMap.erase(victimIt);
            // C2: Remove from ZCBaseline zone cache
            if (m_policy == POLICY_ZC_BASELINE) {
                for (auto& nb : m_neighborApps)
                    if (nb) nb->NotifyDataForward(victim, UINT32_MAX); // signal eviction
            }
        }
    }

    CacheEntry entry;
    entry.objectId      = objectId;
    entry.insertTime    = now;
    entry.lastAccessTime = now;
    entry.accessCount   = 1;
    entry.localScore    = 0.0;
    entry.mzccScore     = 0.0;

    m_cacheList.push_front(entry);
    m_cacheMap[objectId] = m_cacheList.begin();

    // C2: Notify ZCBaseline neighbors of new cached object
    if (m_policy == POLICY_ZC_BASELINE) {
        for (auto& nb : m_neighborApps)
            if (nb) nb->NotifyDataForward(objectId, m_nodeIndex);
    }
}

double MzccCacheApp::ComputeLocalScore(const CacheEntry& entry) const {
    if (m_policy == POLICY_MZCC_1H && m_oneHopLfu) return static_cast<double>(entry.accessCount);
    double now = Simulator::Now().GetSeconds();
    switch (m_policy) {
        case POLICY_LRU:
        case POLICY_MZCC_LRU:
        case POLICY_MZCC_1H:
        case POLICY_MZCC_DZAR:
            return -(now - entry.lastAccessTime);
        case POLICY_LFU:
        case POLICY_MZCC_LFU:
            return (double)entry.accessCount;
        default:
            return -(now - entry.lastAccessTime);
    }
}

// ============================================================
// C3: Rank-percentile normalization
//
// U(c) = α · rank(P_local(c)) + (1−α) · rank(P_zone(c))
//
// where rank(·) returns the percentile rank ∈ [0, 1] of the value
// within the current distribution. This eliminates scale mismatch
// between P_local ∈ [0,1] and P_zone = distinctReq/nz ∈ [0,1]
// which have very different empirical distributions.
//
// Reference justification in paper:
//   "The original U(c) = α·P_local + (1−α)·P_zone mixes quantities
//    with incompatible distributions (P_local bimodal near 0/1,
//    P_zone highly skewed Zipf). Rank-based normalization ensures
//    both terms contribute symmetrically to the eviction decision."
// ============================================================
double MzccCacheApp::ComputePercentileRank(
    double value, const std::vector<double>& values) const
{
    if (values.empty()) return 0.5;
    uint32_t nBelow = 0;
    for (double v : values) {
        if (v < value) nBelow++;
    }
    return (double)nBelow / (double)values.size();
}

uint32_t MzccCacheApp::SelectEvictionVictim(void) {
    if (m_cacheList.empty()) return UINT32_MAX;

    // Pure LRU: evict back of list
    if (m_policy == POLICY_LRU || m_policy == POLICY_CACHE_DATA ||
        m_policy == POLICY_CACHE_PATH || m_policy == POLICY_HYBRID_CACHE ||
        m_policy == POLICY_ZC_BASELINE || m_policy == POLICY_DISCOVERY) {
        return m_cacheList.back().objectId;
    }

    // Pure LFU
    if (m_policy == POLICY_LFU) {
        auto minIt = std::min_element(m_cacheList.begin(), m_cacheList.end(),
            [](const CacheEntry& a, const CacheEntry& b) {
                return a.accessCount < b.accessCount;
            });
        return minIt->objectId;
    }

    // MZCC_LRU, MZCC_LFU, MZCC_1H — C3: Rank-percentile composite score
    if (m_policy == POLICY_MZCC_LRU || m_policy == POLICY_MZCC_LFU ||
        m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR) {

        // Step 1: Collect raw local scores and ZCDI scores
        std::vector<double> localScores;
        std::vector<double> zcdiScores;
        localScores.reserve(m_cacheList.size());
        zcdiScores.reserve(m_cacheList.size());

        for (const auto& e : m_cacheList) {
            localScores.push_back(ComputeLocalScore(e));
            double zcdi = (m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR)
                          ? GetNormalizedZcdi1H(e.objectId)
                          : GetNormalizedZcdi(e.objectId);
            zcdiScores.push_back(zcdi);
        }

        // Step 2: Compute composite rank-percentile score per entry
        // U(c) = α · rank(P_local) + (1−α) · rank(P_zone)
        // Evict the entry with the MINIMUM U(c)
        uint32_t victimId = m_cacheList.back().objectId;
        double minScore = std::numeric_limits<double>::max();

        double alpha = m_alpha;
        if (m_adaptiveDegree && m_policy == POLICY_MZCC_1H && m_olsrRouting) {
            double degree = 0.0;
            for (const auto& neighbor : m_olsrRouting->GetNeighbors()) {
                if (neighbor.status == olsr::NeighborTuple::STATUS_SYM) ++degree;
            }
            if (m_adaptiveDegree == 2) {
                const double now = Simulator::Now().GetSeconds();
                if (m_smoothedDegree < 0.0) {
                    m_smoothedDegree = degree;
                    m_degreeSampleTime = now;
                } else if (now - m_degreeSampleTime >= m_helloInterval) {
                    const double weight = 1.0 - std::exp(-(now - m_degreeSampleTime) / 6.0);
                    m_smoothedDegree += weight * (degree - m_smoothedDegree);
                    m_degreeSampleTime = now;
                }
                degree = m_smoothedDegree;
            }
            alpha = 0.1 + 0.8 / (1.0 + degree / 3.0);
        }
        size_t idx = 0;
        for (const auto& e : m_cacheList) {
            double rankLocal = ComputePercentileRank(localScores[idx], localScores);
            double rankZone  = ComputePercentileRank(zcdiScores[idx],  zcdiScores);

            // C3: Combined rank-percentile score
            double U = alpha * rankLocal + (1.0 - alpha) * rankZone;

            if (U < minScore || (m_zcdiVariant && std::abs(U-minScore) <= 1e-12 &&
                localScores[idx] < ComputeLocalScore(*m_cacheMap.at(victimId)))) {
                minScore = U;
                victimId = e.objectId;
            }
            ++idx;
        }
        if (m_collectingStats) {
            ++m_stats.evictionDecisions;
            if (victimId != m_cacheList.back().objectId) ++m_stats.evictionDiffLru;
            m_stats.evictionCandidateCount += zcdiScores.size();
            const double minZone = *std::min_element(zcdiScores.begin(), zcdiScores.end());
            for (double z : zcdiScores) {
                if (z > 0) ++m_stats.evictionPositiveZcdi;
                if (z == minZone) ++m_stats.evictionMinZoneTies;
            }
        }
        return victimId;
    }

    return m_cacheList.back().objectId;
}

// ============================================================
// C2: Cooperative baseline hooks
// ============================================================
void MzccCacheApp::NotifyDataForward(uint32_t objectId, uint32_t fromNodeId) {
    // Called by neighboring nodes when they forward/cache an object
    if (m_policy == POLICY_ZC_BASELINE) {
        // Maintain awareness of which objects neighbors have
        // (already handled via direct IsCached() queries)
    }
}

void MzccCacheApp::NotifyPathForward(uint32_t objectId, uint32_t holderId) {
    // C2: Called by a node that has just served objectId, so we record it
    if (m_policy == POLICY_CACHE_PATH || m_policy == POLICY_HYBRID_CACHE) {
        double now = Simulator::Now().GetSeconds();
        // Update or add path entry
        bool found = false;
        for (auto& pe : m_pathCache) {
            if (pe.objectId == objectId) {
                pe.holderId   = holderId;
                pe.insertTime = now;
                found = true;
                break;
            }
        }
        if (!found) {
            m_pathCache.emplace_back(objectId, holderId, now, m_W);
        }
    }
}

bool MzccCacheApp::SearchZoneCache(uint32_t objectId, uint32_t& holderId) {
    for (auto& nb : m_neighborApps) {
        if (nb && nb->IsCached(objectId)) {
            holderId = nb->m_nodeIndex;
            return true;
        }
    }
    return false;
}

void MzccCacheApp::HandleCacheDataForward(uint32_t objectId) {
    // This node received data from server — CacheData: store it
    if (!IsCached(objectId)) {
        InsertIntoCache(objectId);
    }
}

void MzccCacheApp::HandleCachePathForward(uint32_t objectId, uint32_t holderId) {
    double now = Simulator::Now().GetSeconds();
    NotifyPathForward(objectId, holderId);
}

bool MzccCacheApp::LookupPathCache(uint32_t objectId, uint32_t& holderId) {
    double now = Simulator::Now().GetSeconds();
    EvictExpiredPathEntries();
    for (const auto& pe : m_pathCache) {
        if (pe.objectId == objectId && !pe.IsExpired(now)) {
            holderId = pe.holderId;
            return true;
        }
    }
    return false;
}

void MzccCacheApp::EvictExpiredPathEntries() {
    double now = Simulator::Now().GetSeconds();
    m_pathCache.erase(
        std::remove_if(m_pathCache.begin(), m_pathCache.end(),
            [now](const PathCacheEntry& pe) { return pe.IsExpired(now); }),
        m_pathCache.end());
}

// ============================================================
// ZCDI management
// ============================================================
void MzccCacheApp::AggregateZcdiFromRequest(uint32_t objectId) {
    double now = Simulator::Now().GetSeconds();
    m_requestWindow.push_back(RequestRecord(m_nodeIndex, objectId, now));
    PurgeOldZcdiRecords();

    // Maintain local demand at every node so non-ZC nodes can advertise useful Top-K.
    // The holder is only known when the data actually exists in the local cache.
    std::set<uint32_t> distinctNodes;
    for (const auto& rec : m_requestWindow) {
        if (rec.objectId == objectId) distinctNodes.insert(rec.nodeId);
    }
    uint32_t currentHolder = IsCached(objectId) ? m_nodeIndex : UINT32_MAX;
    m_zcdiTable[objectId] = {currentHolder, static_cast<uint32_t>(distinctNodes.size())};
}

void MzccCacheApp::PurgeOldZcdiRecords(void) {
    const double cutoff = Simulator::Now().GetSeconds() - m_W;
    // The request deque is sorted by the time of the latest observation.
    while (!m_requestWindow.empty() &&
           m_requestWindow.front().timestamp < cutoff) {
        m_requestWindow.pop_front();
    }
    m_windowStart = cutoff;

    // An expired requester must not survive in m_zcdiTable: previously
    // only the deque was purged while stale counts remained indefinitely.
    std::map<uint32_t, std::set<uint32_t>> activeRequesters;
    for (const auto& observation : m_requestWindow) {
        activeRequesters[observation.objectId].insert(observation.nodeId);
    }
    for (auto it = m_zcdiTable.begin(); it != m_zcdiTable.end();) {
        const auto active = activeRequesters.find(it->first);
        if (active == activeRequesters.end()) {
            it = m_zcdiTable.erase(it);
        } else {
            it->second.second = static_cast<uint32_t>(active->second.size());
            // A local holder announcement must follow cache insertion as
            // well as eviction. Otherwise received data can remain listed
            // with an unknown holder until another local request arrives.
            if (IsCached(it->first)) {
                it->second.first = m_nodeIndex;
            } else if (it->second.first == m_nodeIndex) {
                it->second.first = UINT32_MAX;
            }
            // Remote holder existence still requires packet-level verification.
            ++it;
        }
    }
    for (const auto& active : activeRequesters) {
        if (m_zcdiTable.find(active.first) == m_zcdiTable.end()) {
            const uint32_t holder =
                IsCached(active.first) ? m_nodeIndex : UINT32_MAX;
            m_zcdiTable.emplace(active.first,
                                std::make_pair(holder,
                                               static_cast<uint32_t>(active.second.size())));
        }
    }
}

double MzccCacheApp::GetNormalizedZcdi(uint32_t objectId) const {
    const double now = Simulator::Now().GetSeconds();
    const double ttl = 3.0 * m_helloInterval;
    const double nz = (double)(m_zoneSize > 0 ? m_zoneSize : 10);
    uint32_t bestDistinctRequesters = 0;
    if (m_isZC) {
        const auto local = m_zcdiTable.find(objectId);
        if (local != m_zcdiTable.end()) bestDistinctRequesters = local->second.second;
    }
    for (const auto& zone : m_neighborZoneZcdi) {
        const auto stamp = m_neighborZoneZcdiAt.find(zone.first);
        if (stamp == m_neighborZoneZcdiAt.end() || now - stamp->second > ttl) continue;
        const auto entry = zone.second.find(objectId);
        if (entry != zone.second.end()) bestDistinctRequesters = std::max(bestDistinctRequesters, entry->second.second);
    }
    if (bestDistinctRequesters == 0) {
        const auto local = m_zcdiTable.find(objectId);
        if (local != m_zcdiTable.end()) bestDistinctRequesters = local->second.second;
    }
    return std::min(1.0, (double)bestDistinctRequesters / nz);
}

// ============================================================
// C4: MZCC-1H — ZC-free distributed ZCDI lookup
// Each node maintains m_neighborTopK[neighborId] → their Top-K
// No aggregation via ZC, information is incomplete but sufficient.
// ============================================================
double MzccCacheApp::GetNormalizedZcdi1H(uint32_t objectId) const {
    // Each fresh one-hop neighbor is one distinct requester at most. Do not
    // sum the advertised count field: that would double-count requesters
    // when summaries are relayed or contain overlapping observations.
    const double now = Simulator::Now().GetSeconds();
    const double ttl = 3.0 * m_helloInterval;
    if (m_zcdiVariant >= 2 && m_nativeHelloZcdi) {
        double demand = 0.0;
        uint32_t copies = 0;
        for (const auto& kv : m_neighborTopK) {
            const auto stamp = m_neighborTopKReceivedAt.find(kv.first);
            if (stamp == m_neighborTopKReceivedAt.end() || now - stamp->second > ttl) continue;
            const auto report = m_neighborDemand.find(kv.first);
            if (report == m_neighborDemand.end()) continue;
            const auto item = report->second.find(objectId);
            if (item != report->second.end()) demand += item->second;
            for (const auto& e : kv.second) {
                if (std::get<0>(e) == objectId && std::get<1>(e) == kv.first) { ++copies; break; }
            }
        }
        // Neighbor-only demand; local recency is already represented by rankLocal.
        return demand / (1.0 + (m_zcdiVariant >= 3 ? 0.5 * copies : 0.0));
    }
    uint32_t requesterCount = 0;
    uint32_t activeNeighborCount = 0;

    for (const auto& kv : m_neighborTopK) {
        const auto stamp = m_neighborTopKReceivedAt.find(kv.first);
        if (stamp == m_neighborTopKReceivedAt.end() ||
            now - stamp->second > ttl) continue;
        ++activeNeighborCount;
        const bool neighborRequested = std::any_of(
            kv.second.begin(), kv.second.end(),
            [objectId](const auto& entry) {
                return std::get<0>(entry) == objectId &&
                       std::get<2>(entry) > 0;
            });
        if (neighborRequested) ++requesterCount;
    }

    const bool localRequested = std::any_of(
        m_requestWindow.begin(), m_requestWindow.end(),
        [objectId, this, now](const RequestRecord& rec) {
            return rec.objectId == objectId &&
                   rec.nodeId == m_nodeIndex &&
                   rec.timestamp >= now - m_W;
        });
    if (localRequested) ++requesterCount;

    // Normalize by the currently observed one-hop population (self +
    // fresh neighbors), not a fixed zone size that may not match overlap.
    const uint32_t observedPopulation = activeNeighborCount + 1;
    return std::min(1.0, static_cast<double>(requesterCount) /
                         static_cast<double>(observedPopulation));
}

double MzccCacheApp::ComputeZcdiStaleness(void) const {
    if (m_zcdiTable.empty()) return 0.0;
    double now = Simulator::Now().GetSeconds();
    uint32_t staleCount = 0;
    for (const auto& kv : m_zcdiTable) {
        bool fresh = false;
        for (auto rit = m_requestWindow.rbegin(); rit != m_requestWindow.rend(); ++rit) {
            if (rit->objectId == kv.first &&
                (now - rit->timestamp) < m_helloInterval) {
                fresh = true;
                break;
            }
        }
        if (!fresh) staleCount++;
    }
    return (double)staleCount / (double)m_zcdiTable.size();
}

// C1: Returns (objectId, holderId, count) tuples
std::vector<std::tuple<uint32_t,uint32_t,uint32_t>>
MzccCacheApp::GetTopKZcdi(void) const {
    std::vector<std::tuple<uint32_t,uint32_t,uint32_t>> entries;
    entries.reserve(m_zcdiTable.size());
    for (const auto& kv : m_zcdiTable) {
        entries.emplace_back(kv.first, kv.second.first, kv.second.second);
    }
    if (m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR || m_noZC) {
        // In distributed mode rank a node's local Top-K by request frequency
        // during W; the wire count remains a distinct-requester indicator.
        std::map<uint32_t, uint32_t> localFrequency;
        const double cutoff = Simulator::Now().GetSeconds() - m_W;
        for (const auto& rec : m_requestWindow)
            if (rec.nodeId == m_nodeIndex && rec.timestamp >= cutoff)
                ++localFrequency[rec.objectId];
        std::sort(entries.begin(), entries.end(),
            [&localFrequency](const auto& a, const auto& b) {
                const uint32_t fa = localFrequency[std::get<0>(a)];
                const uint32_t fb = localFrequency[std::get<0>(b)];
                return fa != fb ? fa > fb : std::get<0>(a) < std::get<0>(b);
            });
    } else {
        std::sort(entries.begin(), entries.end(),
            [](const auto& a, const auto& b) {
                return std::get<2>(a) > std::get<2>(b);
            });
    }
    if (entries.size() > m_K) entries.resize(m_K);
    return entries;
}

// ============================================================
// C1 + C5: ZCDI beacon
// Extended TLV entry: 10 B (4B objectId + 2B holderId + 2B util + 2B freq)
// C5: Accounts for MAC overhead, retransmissions, and HMAC tag
// ============================================================
// The native mode is valid only with a patched ns-3.40 OLSR. The
// application explicitly hands a binary ZCDI payload to the routing layer;
// no separate UDP ZCDI datagram is sent in this mode.
void MzccCacheApp::PublishNativeZcdi() {
    NS_ABORT_MSG_IF(!m_olsrRouting, "Native ZCDI mode requires patched OLSR");
    NS_ABORT_MSG_IF(m_nodeIndex >= 65535 || m_zoneId >= 65535 ||
                    m_K > mzcc::ZcdiCodec::MAX_ENTRIES,
                    "Native ZCDI IDs/Top-K out of binary codec range");
    mzcc::ZcdiMessage message{};
    message.senderId = static_cast<uint16_t>(m_nodeIndex);
    message.zoneId = static_cast<uint16_t>(m_zoneId);
    // MZCC-1H is fully distributed: every node advertises its own local
    // Top-K and no coordinator-generated aggregate flag is used.
    message.flags = (m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR || m_noZC) ? 0x00 :
                    (m_isZC ? 0x01 : 0x00);
    const auto topK = GetTopKZcdi();
    std::map<uint32_t,uint32_t> frequency;
    uint32_t demandTotal = 0;
    if (m_zcdiVariant >= 2 && m_policy == POLICY_MZCC_1H) {
        message.flags |= 0x02; // score is local request share, not legacy score
        for (const auto& rec : m_requestWindow) {
            if (rec.nodeId == m_nodeIndex && rec.timestamp >= Simulator::Now().GetSeconds() - m_W) {
                ++frequency[rec.objectId]; ++demandTotal;
            }
        }
    }
    for (const auto& item : topK) {
        const auto objectId = std::get<0>(item);
        const auto holder = std::get<1>(item);
        const auto requesters = std::get<2>(item);
        mzcc::ZcdiEntryWire entry{};
        entry.objectId = objectId;
        entry.holderId = holder == UINT32_MAX ? UINT16_MAX :
            static_cast<uint16_t>(std::min<uint32_t>(holder, UINT16_MAX - 1));
        entry.distinctUsers = static_cast<uint16_t>(
            std::min<uint32_t>(requesters, UINT16_MAX));
        entry.score = mzcc::ZcdiCodec::Quantize(
            std::min(1.0, static_cast<double>(requesters) /
                static_cast<double>(std::max<uint32_t>(1, m_zoneSize))));
        if (message.flags & 0x02) entry.score = mzcc::ZcdiCodec::Quantize(
            demandTotal ? static_cast<double>(frequency[objectId]) / demandTotal : 0.0);
        message.entries.push_back(entry);
    }
    m_olsrRouting->SetMzccZcdiHelloPayload(mzcc::ZcdiCodec::Encode(message));
}

void MzccCacheApp::ReceiveNativeZcdi() {
    if (!m_olsrRouting) return;
    const auto& receptions = m_olsrRouting->GetMzccZcdiReceived();
    const auto& receivedAt = m_olsrRouting->GetMzccZcdiReceivedAt();
    const Time now = Simulator::Now();
    for (const auto& item : receptions) {
        const auto stamp = receivedAt.find(item.first);
        if (stamp == receivedAt.end() ||
            now - stamp->second > Seconds(3.0 * m_helloInterval)) continue;
        const auto applied = m_lastNativeZcdiApplied.find(item.first);
        if (applied != m_lastNativeZcdiApplied.end() &&
            stamp->second <= applied->second) continue;
        mzcc::ZcdiMessage decoded{};
        if (!mzcc::ZcdiCodec::Decode(
                item.second.data(), item.second.size(), decoded)) continue;
        if (decoded.senderId == m_nodeIndex) continue;

        std::vector<std::tuple<uint32_t,uint32_t,uint32_t>> tuples;
        tuples.reserve(decoded.entries.size());
        for (const auto& entry : decoded.entries) {
            if (entry.objectId == 0 || entry.objectId > m_catalogSize) continue;
            tuples.emplace_back(entry.objectId,
                entry.holderId == UINT16_MAX ? UINT32_MAX : entry.holderId,
                entry.distinctUsers);
        }

        if (m_noZC || m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR) {
            // Fully distributed mode: every node stores each neighbor's
            // local Top-K independently. No ZC aggregation or zone filter.
            auto& demand = m_neighborDemand[decoded.senderId];
            demand.clear();
            if (decoded.flags & 0x02) {
                for (const auto& entry : decoded.entries)
                    if (entry.objectId > 0 && entry.objectId <= m_catalogSize)
                        demand[entry.objectId] = static_cast<double>(entry.score) / 65535.0;
            }
            m_neighborTopK[decoded.senderId] = tuples;
            m_neighborTopKReceivedAt[decoded.senderId] =
                stamp->second.GetSeconds();
            if (m_policy == POLICY_MZCC_DZAR) {
                const Ipv4Address senderAddress = item.first;
                for (const auto& entry : tuples) {
                    const uint32_t object = std::get<0>(entry);
                    const uint32_t holder = std::get<1>(entry);
                    if (object > 0 && object <= m_catalogSize &&
                        holder == decoded.senderId && std::get<2>(entry) > 0) {
                        m_holderCandidates[object][decoded.senderId] =
                            HolderCandidate{decoded.senderId, senderAddress,
                                            stamp->second.GetSeconds()};
                    }
                }
            }
            if (m_collectingStats) ++m_stats.nativeZcdiReceived;
        } else if ((decoded.flags & 0x01) != 0) {
            auto& zoneTable = m_neighborZoneZcdi[decoded.zoneId];
            zoneTable.clear();
            for (const auto& entry : tuples) {
                zoneTable[std::get<0>(entry)] =
                    std::make_pair(std::get<1>(entry), std::get<2>(entry));
            }
            m_neighborZoneZcdiAt[decoded.zoneId] = stamp->second.GetSeconds();
            if (m_collectingStats) ++m_stats.nativeZcdiReceived;
        } else if (m_isZC && decoded.zoneId == m_zoneId) {
            UpdateZcdiFromBeacon(decoded.senderId, tuples,
                                 stamp->second.GetSeconds());
        }
        m_lastNativeZcdiApplied[item.first] = stamp->second;
    }

    const double nowSeconds = now.GetSeconds();
    const double ttl = 3.0 * m_helloInterval;
    for (auto it = m_neighborTopKReceivedAt.begin();
         it != m_neighborTopKReceivedAt.end();) {
        if (nowSeconds - it->second > ttl) {
            m_neighborTopK.erase(it->first);
            m_neighborDemand.erase(it->first);
            it = m_neighborTopKReceivedAt.erase(it);
        } else {
            ++it;
        }
    }
    for (auto objectIt = m_holderCandidates.begin();
         objectIt != m_holderCandidates.end();) {
        auto& holders = objectIt->second;
        for (auto holderIt = holders.begin(); holderIt != holders.end();) {
            if (nowSeconds - holderIt->second.lastSeen > ttl)
                holderIt = holders.erase(holderIt);
            else
                ++holderIt;
        }
        if (holders.empty()) objectIt = m_holderCandidates.erase(objectIt);
        else ++objectIt;
    }
    for (auto it = m_neighborZoneZcdiAt.begin();
         it != m_neighborZoneZcdiAt.end();) {
        if (nowSeconds - it->second > ttl) {
            m_neighborZoneZcdi.erase(it->first);
            it = m_neighborZoneZcdiAt.erase(it);
        } else {
            ++it;
        }
    }
}

void MzccCacheApp::SendZcdiBeacon(void) {
    double now = Simulator::Now().GetSeconds();

    std::ostringstream payload;
    payload << m_nodeIndex << "," << m_zoneId << ",";

    // Expire demand before selecting advertised Top-K entries.
    PurgeOldZcdiRecords();
    if (m_nativeHelloZcdi) {
        ReceiveNativeZcdi();
        PublishNativeZcdi();
    }
    auto topK = GetTopKZcdi();
    payload << topK.size();
    for (const auto& e : topK) {
        // C1: Include holderId in the serialized payload
        payload << "," << std::get<0>(e)       // objectId
                << "," << std::get<1>(e)        // holderId  ← NEW
                << "," << std::get<2>(e);       // count
    }

    std::string msg = payload.str();

    // C1: Beacon size = 7 B header + K × 10 B per entry
    // (4B objectId + 2B holderId + 2B util + 2B freq = 10 B)
    uint32_t rawPayload = 7 + (uint32_t)topK.size() * 10;

    // C5: Analytical estimates, NOT ns-3 MAC trace measurements.
    uint32_t macOverhead  = static_cast<uint32_t>(rawPayload * MAC_OVERHEAD_RATIO);
    uint32_t retxOverhead = static_cast<uint32_t>(
        rawPayload * MAC_LOSS_RATE / (1.0 - MAC_LOSS_RATE));
    uint32_t hmacOverhead = HMAC_SHA256_BYTES; // one tag per TLV message

    // Size of the descriptive binary TLV is not the serialized UDP
    // datagram length used by this exploratory implementation. Account
    // actual application bytes separately; estimated MAC/HMAC/retx fields
    // remain analytical approximations until packet-trace instrumentation.
    const uint32_t wireBytes = m_nativeHelloZcdi
        ? 4 + rawPayload // private HELLO trailer marker + length + ZCDI bytes
        : static_cast<uint32_t>(
            std::to_string(static_cast<int>(MSG_ZCDI_BEACON)).size()
            + 1 + msg.size()); // msgType + '|' + CSV body
    // The composite overhead is an ESTIMATE: actual UDP app bytes plus
    // analytically assumed (not observed) link/security overhead.
    const uint32_t totalBeaconBytes =
        wireBytes + macOverhead + retxOverhead + hmacOverhead;
    m_beaconBytesSent += wireBytes;

    if (m_collectingStats) {
        m_stats.zcdiBeaconBytes    += wireBytes;
        m_stats.macOverheadBytes   += macOverhead;
        m_stats.retransmissionBytes += retxOverhead;
        m_stats.hmacBytes          += hmacOverhead;
        m_stats.totalControlBytes  += totalBeaconBytes;
    }

    // C4: MZCC-1H — broadcast to ALL 1-hop neighbors (no ZC aggregation)
    // This is the same cost as MZCC per node; the difference is there
    // is no centralized ZC aggregation step.
    if (!m_nativeHelloZcdi) {
        BroadcastMessage(MSG_ZCDI_BEACON, msg, MZCC_BEACON_PORT);
    }

    // Schedule next beacon (T_HELLO + OLSR jitter)
    double jitter = m_helloInterval * 0.25 * m_uniformRv->GetValue();
    m_beaconEvent = Simulator::Schedule(
        Seconds(m_helloInterval + jitter),
        &MzccCacheApp::SendZcdiBeacon, this);

    NS_LOG_DEBUG("Node " << m_nodeIndex << ": ZCDI beacon sent "
                 << "raw=" << rawPayload << "B "
                 << "total=" << totalBeaconBytes << "B "
                 << "entries=" << topK.size());
}

// C1: Updated to accept (objectId, holderId, count) tuples
void MzccCacheApp::UpdateZcdiFromBeacon(
    uint32_t senderId,
    const std::vector<std::tuple<uint32_t,uint32_t,uint32_t>>& topK,
    double timestamp)
{
    // C4: MZCC-1H — store neighbor's Top-K directly, no ZC aggregation
    if (m_noZC || m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR) {
        m_neighborTopK[senderId] = topK;
        m_neighborTopKReceivedAt[senderId] = timestamp;
        return;
    }

    if (!m_isZC) return; // Only ZC aggregates in standard MZCC

    double now = Simulator::Now().GetSeconds();

    // Do not synthesize historical requests from a count: doing so turns one
    // neighbor's report into fabricated events and invalidates distinct-user metrics.
    // Each beacon contributes at most one known requesting node per object.
    for (const auto& e : topK) {
        const uint32_t objId = std::get<0>(e);
        const uint32_t holderId = std::get<1>(e);
        const uint32_t count = std::get<2>(e);
        if (count == 0) continue;
        // A repeated beacon refreshes evidence for this sender/object, not
        // an extra distinct requester. Remove the old observation before
        // appending it so the deque remains ordered by observation time.
        for (auto it = m_requestWindow.begin(); it != m_requestWindow.end(); ) {
            if (it->nodeId == senderId && it->objectId == objId) {
                it = m_requestWindow.erase(it);
            } else {
                ++it;
            }
        }
        m_requestWindow.emplace_back(senderId, objId, now);
        if (holderId != UINT32_MAX) {
            auto existing = m_zcdiTable.find(objId);
            if (existing == m_zcdiTable.end())
                m_zcdiTable.emplace(objId, std::make_pair(holderId, 0u));
            else
                existing->second.first = holderId;
        }
    }
    PurgeOldZcdiRecords();
    std::map<uint32_t, std::set<uint32_t>> requesters;
    for (const auto& rec : m_requestWindow)
        requesters[rec.objectId].insert(rec.nodeId);
    for (const auto& entry : requesters) {
        auto existing = m_zcdiTable.find(entry.first);
        if (existing == m_zcdiTable.end())
            m_zcdiTable.emplace(entry.first,
                std::make_pair(UINT32_MAX, static_cast<uint32_t>(entry.second.size())));
        else
            existing->second.second = static_cast<uint32_t>(entry.second.size());
    }
}

// ============================================================
// ZC Election
// ============================================================
double MzccCacheApp::ComputeScoreZC(void) const {
    // Use actual OLSR-detected symmetric neighbors in native transport
    // rather than the static list of zone-member node indices.
    uint32_t n1 = static_cast<uint32_t>(m_neighborSet.size());
    if (m_nativeHelloZcdi && m_olsrRouting) {
        n1 = 0;
        for (const auto& neighbor : m_olsrRouting->GetNeighbors()) {
            if (neighbor.status == olsr::NeighborTuple::STATUS_SYM) ++n1;
        }
    }
    double avgLoss = 0.0;
    if (!m_linkQuality.empty()) {
        for (const auto& kv : m_linkQuality) avgLoss += kv.second;
        avgLoss /= (double)m_linkQuality.size();
    }
    return (double)n1 * (1.0 - avgLoss);
}

void MzccCacheApp::RunZcElection(void) {
    TracePacketEvent(0, 0, "zc_election");
    double now = Simulator::Now().GetSeconds();
    m_scoreZC = ComputeScoreZC();

    if (m_currentZCId == UINT32_MAX || m_zcFailed) {
        NS_LOG_INFO("Node " << m_nodeIndex << ": ZC election at t=" << now);

        std::ostringstream payload;
        payload << m_nodeIndex << "," << std::fixed
                << std::setprecision(4) << m_scoreZC;

        // C5: Election overhead = 2 TC messages × 100 B each
        uint32_t electionBytes = 200; // 2 TC messages (RFC 3626)
        m_electionBytesSent += electionBytes;
        if (m_collectingStats) {
            m_stats.zcElectionBytes   += electionBytes;
            m_stats.totalControlBytes += electionBytes;
        }
        BroadcastMessage(MSG_ZC_ELECTION, payload.str(), MZCC_PORT);

        if (m_scoreZC >= m_currentZCScore ||
            m_currentZCId == UINT32_MAX || m_zcFailed) {
            m_isZC           = true;
            m_zcHeartbeatCount = 0;
            m_currentZCId    = m_nodeIndex;
            m_currentZCScore = m_scoreZC;
            m_zcFailed       = false;
            m_missedHeartbeats = 0;

            if (m_collectingStats) {
                m_stats.zcElections++;
                // C5: Record recovery time
                if (m_zcFailureDetectedTime > 0) {
                    m_stats.zcRecoveredAt = now;
                }
            }

            std::ostringstream announce;
            announce << m_nodeIndex << "," << m_zoneId << "," << m_scoreZC;
            SendZcControl(MSG_ZC_ANNOUNCE, announce.str());

            m_heartbeatEvent = Simulator::Schedule(
                Seconds(m_helloInterval), &MzccCacheApp::SendZcHeartbeat, this);

            NS_LOG_INFO("Node " << m_nodeIndex << " elected ZC Score=" << m_scoreZC);
        }
    }

    if (!m_isZC && m_currentZCId != UINT32_MAX) {
        double timeSince = now - m_lastZCHeartbeat;
        // Count elapsed heartbeat periods, not consecutive timer observations.
        m_missedHeartbeats = static_cast<uint32_t>(std::max(0.0, timeSince) / m_helloInterval);

        if (m_missedHeartbeats >= 3) {
            NS_LOG_INFO("Node " << m_nodeIndex << ": ZC failure detected!");
            m_zcFailed       = true;
            m_currentZCId    = UINT32_MAX;
            m_currentZCScore = 0.0;
            m_zcFailureDetectedTime = now;
            if (m_collectingStats) {
                m_stats.zcFailures++;
                m_stats.zcFailureDetectedAt = now; // C5
            }
        }
    }

    m_electionEvent = Simulator::Schedule(
        Seconds(m_helloInterval), &MzccCacheApp::RunZcElection, this);
}

void MzccCacheApp::HandleZcAnnounce(uint32_t announcerId, double score) {
    TracePacketEvent(0, 0, "zc_announce", announcerId);
    if (announcerId == m_nodeIndex || !std::isfinite(score) || score < 0.0)
        return;

    // Resolve equal-score candidates deterministically. Without a tie-break,
    // every node can declare itself ZC and refuse to relinquish the role.
    // A higher score wins only beyond the configured hysteresis threshold;
    // equal scores choose the lowest node ID.
    const bool noCoordinator = (m_currentZCId == UINT32_MAX || m_zcFailed);
    // Competing leaders must resolve their conflict without hysteresis.
    const bool betterScore = score > m_currentZCScore * (m_isZC ? 1.0 : (1.0 + m_theta));
    const bool tiedScore =
        std::abs(score - m_currentZCScore) <=
        1e-9 * std::max(1.0, std::abs(m_currentZCScore));
    const bool deterministicTieWin =
        tiedScore && announcerId < m_currentZCId;
    if (announcerId == m_currentZCId && !m_isZC && !noCoordinator) {
        m_currentZCScore = score;
        m_lastZCHeartbeat = Simulator::Now().GetSeconds();
        m_missedHeartbeats = 0;
        return;
    }
    if (noCoordinator || betterScore || deterministicTieWin) {
        if (m_isZC) {
            // Cancel coordinator-only operations after losing an election.
            m_heartbeatEvent.Cancel();
            m_failureEvent.Cancel();
        }
        m_isZC            = false;
        m_currentZCId     = announcerId;
        m_currentZCScore  = score;
        m_zcFailed        = false;
        m_missedHeartbeats = 0;
        m_lastZCHeartbeat  = Simulator::Now().GetSeconds();
    }
}

void MzccCacheApp::HandleZcFailure(void) {
    NS_LOG_INFO("Node " << m_nodeIndex << ": ZC FAILURE at t="
                << Simulator::Now().GetSeconds());
    if (!m_isZC) return;
    // E11 models a permanent coordinator-role failure, not an IP/node crash.
    // Preserve the data plane and OLSR so recovery is isolated from topology loss.
    m_heartbeatEvent.Cancel();
    m_isZC = false;
    m_electionEvent.Cancel();
    if (m_collectingStats) m_stats.zcInjectedFailures++;
}

void MzccCacheApp::SendZcControl(MzccMsgType type, const std::string& payload) {
    if (!m_sendSocket) return;
    // Preserve local broadcast for every announcement and heartbeat.
    BroadcastMessage(type, payload, MZCC_PORT);
    // Routed announcements only: avoid per-peer unicast on every heartbeat.
    // This is an experimental hybrid; remote leader leases are not guaranteed.
    if (!m_nativeHelloZcdi || type != MSG_ZC_ANNOUNCE || !m_olsrRouting) return;
    for (const auto& peer : m_zonePeerAddresses) {
        bool direct = false;
        for (const auto& neighbor : m_olsrRouting->GetNeighbors()) {
            if (neighbor.neighborMainAddr == peer &&
                neighbor.status == olsr::NeighborTuple::STATUS_SYM) {
                direct = true;
                break;
            }
        }
        if (!direct) SendMessage(m_sendSocket, peer, MZCC_PORT, type, payload);
    }
}

void MzccCacheApp::SendZcHeartbeat(void) {
    if (!m_isZC) return;
    TracePacketEvent(0, 0, "zc_heartbeat");
    std::ostringstream p;
    p << m_nodeIndex << "," << m_zoneId << "," << m_currentZCScore;
    // Every second heartbeat also refreshes remote leases via routed announcements.
    // At the default 2 s HELLO interval this is one refresh every 4 s.
    ++m_zcHeartbeatCount;
    SendZcControl(m_zcHeartbeatCount % 2 == 0 ? MSG_ZC_ANNOUNCE : MSG_ZC_HEARTBEAT, p.str());
    m_heartbeatEvent = Simulator::Schedule(
        Seconds(m_helloInterval), &MzccCacheApp::SendZcHeartbeat, this);
}

// ============================================================
// Discovery baseline
// ============================================================
void MzccCacheApp::SendDiscoveryQuery(uint32_t objectId) {
    std::ostringstream payload;
    payload << m_nodeIndex << "," << objectId << ",TTL=5";
    uint32_t overhead = 64 + 4;
    m_discoveryBytesSent += overhead;
    if (m_collectingStats) m_stats.discoveryBytes += overhead;
    BroadcastMessage(MSG_DISCOVERY_QUERY, payload.str(), MZCC_DISCOVERY_PORT);
}

void MzccCacheApp::HandleDiscoveryQuery(uint32_t objectId, uint32_t queryerId) {
    if (IsCached(objectId)) {
        uint32_t replyOverhead = 128;
        m_discoveryBytesSent += replyOverhead;
        if (m_collectingStats) m_stats.discoveryBytes += replyOverhead;
    }
}

void MzccCacheApp::HandleDiscoveryReply(uint32_t objectId, double latency) {
    InsertIntoCache(objectId);
    if (m_collectingStats) RecordRequest(objectId, true, false, latency);
}

// ============================================================
// C5: ZHR time-series logging (for E11 recovery curve)
// ============================================================
void MzccCacheApp::LogZhrSample(double now) {
    if (!m_zhrLog) {
        std::string fname = "zhr_recovery_node" + std::to_string(m_nodeIndex) + ".csv";
        m_zhrLog = new std::ofstream(fname);
        if (m_zhrLog->is_open()) {
            *m_zhrLog << "time_s,zhr_pct,is_zc,missed_heartbeats\n";
        }
    }
    if (m_zhrLog && m_zhrLog->is_open()) {
        double zhr = m_stats.GetZHR() * 100.0;
        *m_zhrLog << std::fixed << std::setprecision(3)
                  << now << "," << zhr << ","
                  << (m_isZC ? 1 : 0) << ","
                  << m_missedHeartbeats << "\n";
    }
    m_zhrLogEvent = Simulator::Schedule(
        Seconds(1.0), &MzccCacheApp::LogZhrSample, this, now + 1.0);
}

// ============================================================
// Network I/O
// ============================================================
// ============================================================
// Optional measured UDP content transport (experimental, no oracle).
// This is *not* yet native OLSR HELLO/ZCDI integration. A node with the
// object responds immediately; the content origin responds after 40 ms.
// RTT is observed at the requester; timeouts are recorded as failed requests.
// ============================================================
static std::string MzccIpv4ToString(Ipv4Address address) {
    std::ostringstream out;
    out << address;
    return out.str();
}

// Deterministic object bytes let the requester verify that the received
// content is the requested object, not merely a correctly sized datagram.
static std::string BuildMzccObjectPayload(uint32_t objectId, uint32_t bytes) {
    std::string payload(bytes, '\0');
    uint32_t state = objectId ^ 0xA5A5A5A5u;
    for (uint32_t i = 0; i < bytes; ++i) {
        state = state * 1664525u + 1013904223u;
        payload[i] = static_cast<char>((state >> 24) & 0xffu);
    }
    return payload;
}

// FNV-1a 64-bit is used as a deterministic simulation checksum, not as a
// cryptographic authenticity mechanism.
static uint64_t ComputeMzccPayloadDigest(const std::string& payload) {
    uint64_t digest = 14695981039346656037ULL;
    for (unsigned char byte : payload) {
        digest ^= byte;
        digest *= 1099511628211ULL;
    }
    return digest;
}

void MzccCacheApp::TracePacketEvent(uint32_t requestId, uint32_t objectId,
                                    const std::string& event,
                                    uint32_t holderId,
                                    const std::string& responseSource,
                                    int payloadHashValid,
                                    const std::string& terminalState) {
    if (!m_requestTraceLog || !m_requestTraceLog->is_open()) return;
    *m_requestTraceLog << m_requestTraceRunId << ","
        << m_requestTraceSeed << "," << m_nodeIndex << ","
        << requestId << "," << objectId << "," << event << ","
        << std::fixed << std::setprecision(9)
        << Simulator::Now().GetSeconds() << "," << holderId << ","
        << (responseSource.empty() ? "-" : responseSource) << ",";
    if (payloadHashValid >= 0) *m_requestTraceLog << payloadHashValid;
    *m_requestTraceLog << "," << terminalState << "\n";
}

void MzccCacheApp::BeginPacketRequest(uint32_t objectId) {
    const uint32_t requestId = ++m_nextPacketRequestId;
    PendingPacketRequest pending;
    pending.objectId = objectId;
    pending.startedAt = Simulator::Now();
    // Allow bounded origin retries to survive transient OLSR route convergence.
    pending.timeout = Simulator::Schedule(Seconds(6.0),
        &MzccCacheApp::PacketRequestTimeout, this, requestId);
    m_pendingPacketRequests.emplace(requestId, pending);
    TracePacketEvent(requestId, objectId, "request_started");

    std::ostringstream payload;
    payload << m_nodeIndex << "," << requestId << "," << objectId << "," << m_zoneId;
    const bool cooperative = (m_policy == POLICY_MZCC_LRU ||
        m_policy == POLICY_MZCC_LFU || m_policy == POLICY_MZCC_1H ||
        m_policy == POLICY_MZCC_DZAR || m_policy == POLICY_ZC_BASELINE ||
        m_policy == POLICY_DISCOVERY || m_policy == POLICY_CACHE_DATA ||
        m_policy == POLICY_CACHE_PATH || m_policy == POLICY_HYBRID_CACHE);
    if (!cooperative || !m_packetCooperation) {
        ForwardPacketRequestToOrigin(requestId);
        return;
    }

    if (m_policy == POLICY_MZCC_DZAR) {
        const double now = Simulator::Now().GetSeconds();
        const double ttl = 3.0 * m_helloInterval;
        auto candidates = m_holderCandidates.find(objectId);
        const HolderCandidate* best = nullptr;
        if (candidates != m_holderCandidates.end()) {
            for (const auto& item : candidates->second) {
                const auto& candidate = item.second;
                if (candidate.nodeId == m_nodeIndex ||
                    candidate.address == Ipv4Address::GetAny() ||
                    now - candidate.lastSeen > ttl) continue;
                // E32 isolates the link-aware selection hypothesis. A ZCDI
                // holder is eligible only while OLSR currently reports its
                // main address as a symmetric one-hop neighbor. No probing,
                // election, or coordinator state is introduced.
                if (m_linkAwareDzar) {
                    bool symmetric = false;
                    if (m_nativeHelloZcdi && m_olsrRouting) {
                        for (const auto& neighbor : m_olsrRouting->GetNeighbors()) {
                            if (neighbor.status == olsr::NeighborTuple::STATUS_SYM &&
                                neighbor.neighborMainAddr == candidate.address) {
                                symmetric = true;
                                break;
                            }
                        }
                    }
                    if (!symmetric) continue;
                }
                if (!best || candidate.lastSeen > best->lastSeen) best = &candidate;
            }
        }
        if (best) {
            auto& state = m_pendingPacketRequests.at(requestId);
            state.selected = best->address;
            state.targetedAddress = best->address;
            state.acceptedResponders.insert(best->address);
            state.peerAttempted = true;
            TracePacketEvent(requestId, objectId, "peer_selected", best->nodeId, MzccIpv4ToString(best->address));
            state.selectionDone = true;
            if (m_collectingStats) ++m_stats.dzarTargetedRequests;
            std::ostringstream targeted;
            targeted << m_nodeIndex << "," << requestId << "," << objectId
                     << "," << m_zoneId << ",2";
            SendMessage(m_sendSocket, best->address, MZCC_PORT,
                        MSG_CONTENT_REQUEST, targeted.str());
            TracePacketEvent(requestId, objectId, "peer_request_sent", best->nodeId, MzccIpv4ToString(best->address));
            Simulator::Schedule(MilliSeconds(350),
                &MzccCacheApp::StartDiscoveryFallback, this, requestId, false);
        } else {
            StartDiscoveryFallback(requestId, true);
        }
        return;
    }

    m_pendingPacketRequests.at(requestId).peerAttempted = true;
    BroadcastMessage(MSG_CONTENT_REQUEST, payload.str() + ",0", MZCC_PORT);
    TracePacketEvent(requestId, objectId, "peer_request_sent");
    if (m_singleResponder)
        Simulator::Schedule(MilliSeconds(100), &MzccCacheApp::SelectCacheResponder, this, requestId);
    else
        Simulator::Schedule(MilliSeconds(100), &MzccCacheApp::ForwardPacketRequestToOrigin, this, requestId);
}

void MzccCacheApp::StartDiscoveryFallback(uint32_t requestId, bool noCandidate) {
    auto it = m_pendingPacketRequests.find(requestId);
    if (it == m_pendingPacketRequests.end() || !m_sendSocket) return;
    auto& pending = it->second;
    pending.fallbackStarted = true;
    TracePacketEvent(requestId, pending.objectId, "fallback_started");
    // Keep the first targeted holder eligible: its response may arrive after
    // fallback starts. The first complete object response wins the request.
    pending.selected = Ipv4Address::GetAny();
    pending.selectionDone = false;
    pending.offers.clear();
    if (m_collectingStats) {
        ++m_stats.dzarFallbacks;
        if (noCandidate) ++m_stats.dzarNoCandidateFallbacks;
        else ++m_stats.dzarGraceTimeoutFallbacks;
    }
    std::ostringstream payload;
    payload << m_nodeIndex << "," << requestId << "," << pending.objectId
            << "," << m_zoneId << ",0";
    BroadcastMessage(MSG_CONTENT_REQUEST, payload.str(), MZCC_PORT);
    if (m_singleResponder)
        Simulator::Schedule(MilliSeconds(100), &MzccCacheApp::SelectCacheResponder, this, requestId);
    else
        Simulator::Schedule(MilliSeconds(100), &MzccCacheApp::ForwardPacketRequestToOrigin, this, requestId);
}

void MzccCacheApp::SelectCacheResponder(uint32_t requestId) {
    auto it = m_pendingPacketRequests.find(requestId);
    if (it == m_pendingPacketRequests.end() || !m_sendSocket) return;
    it->second.selectionDone = true;
    if (it->second.offers.empty()) {
        ForwardPacketRequestToOrigin(requestId);
        return;
    }
    TryNextCacheResponder(requestId);
}

void MzccCacheApp::TryNextCacheResponder(uint32_t requestId) {
    auto it = m_pendingPacketRequests.find(requestId);
    if (it == m_pendingPacketRequests.end() || !m_sendSocket) return;
    auto& pending = it->second;

    // Try a bounded number of distinct advertised holders sequentially.
    // A complete response from any attempted holder wins; scheduled retries
    // become no-ops once the pending transaction is erased.
    constexpr uint32_t kMaxPeerAttempts = 3;
    constexpr uint32_t kPeerAttemptIntervalMs = 700;
    if (pending.peerAttempts >= kMaxPeerAttempts) {
        ForwardPacketRequestToOrigin(requestId);
        return;
    }

    auto candidate = std::find_if(pending.offers.begin(), pending.offers.end(),
        [&pending](const Ipv4Address& address) {
            return pending.acceptedResponders.count(address) == 0;
        });
    if (candidate == pending.offers.end()) {
        ForwardPacketRequestToOrigin(requestId);
        return;
    }

    pending.selected = *candidate;
    pending.acceptedResponders.insert(pending.selected);
    ++pending.peerAttempts;

    // Test-only mode 3 asks exactly the first selected peer to suppress this
    // response. Later candidate requests use normal peer mode 2.
    const uint32_t requestMode =
        (m_dropSelectedPeerResponse && pending.peerAttempts == 1) ? 3u : 2u;
    std::ostringstream payload;
    payload << m_nodeIndex << "," << requestId << "," << pending.objectId
            << "," << m_zoneId << "," << requestMode;
    SendMessage(m_sendSocket, pending.selected, MZCC_PORT,
                MSG_CONTENT_REQUEST, payload.str());

    if (pending.peerAttempts == 1) {
        TracePacketEvent(requestId, pending.objectId, "peer_selected",
                         UINT32_MAX, MzccIpv4ToString(pending.selected));
    } else {
        TracePacketEvent(requestId, pending.objectId, "peer_retry_sent",
                         UINT32_MAX, MzccIpv4ToString(pending.selected));
    }
    TracePacketEvent(requestId, pending.objectId, "peer_request_sent",
                     UINT32_MAX, MzccIpv4ToString(pending.selected));

    Simulator::Schedule(MilliSeconds(kPeerAttemptIntervalMs),
        &MzccCacheApp::TryNextCacheResponder, this, requestId);
}

void MzccCacheApp::ForwardPacketRequestToOrigin(uint32_t requestId) {
    auto it = m_pendingPacketRequests.find(requestId);
    if (it == m_pendingPacketRequests.end() || !m_sendSocket) return;
    if (m_contentOriginAddress == Ipv4Address::GetAny()) return;

    // Bounded reliable fallback: retry the authoritative origin request when
    // a transient route/packet loss prevents the first response from arriving.
    // The pending request is erased as soon as a complete peer/origin payload
    // is validated, so already-scheduled retries become harmless no-ops.
    constexpr uint32_t kMaxOriginAttempts = 3;
    constexpr uint32_t kOriginRetryIntervalMs = 750;
    auto& pending = it->second;
    if (pending.originAttempts >= kMaxOriginAttempts) return;
    if (m_singleResponder) {
        pending.selectionDone = true;
        pending.originSent = true;
    }

    std::ostringstream payload;
    payload << m_nodeIndex << "," << requestId << ","
            << pending.objectId << "," << m_zoneId;
    SendMessage(m_sendSocket, m_contentOriginAddress, MZCC_PORT,
                MSG_CONTENT_REQUEST, payload.str() + ",1");
    ++pending.originAttempts;
    TracePacketEvent(requestId, pending.objectId, "origin_request_sent", UINT32_MAX, MzccIpv4ToString(m_contentOriginAddress));

    if (pending.originAttempts < kMaxOriginAttempts) {
        Simulator::Schedule(MilliSeconds(kOriginRetryIntervalMs),
            &MzccCacheApp::ForwardPacketRequestToOrigin, this, requestId);
    }
}

void MzccCacheApp::SendPacketResponse(
    Ipv4Address destination, uint32_t requesterId,
    uint32_t requestId, uint32_t objectId, bool cacheHit) {
    if (!m_sendSocket || !m_packetMode) return;
    // Object existence must still hold at the instant of packet send.
    if (cacheHit && !IsCached(objectId)) return;
    if (!cacheHit && !m_contentOrigin) return;
    // Deterministic application-layer fault injection for fallback acceptance tests.
    // The authoritative origin path (cacheHit == false) is deliberately unaffected.
    if (cacheHit && m_dropPeerResponses) {
        ++m_stats.injectedPeerResponseDrops;
        return;
    }
    std::ostringstream payload;
    payload << requesterId << "," << requestId << "," << objectId
            << "," << (cacheHit ? 1 : 0);
    const std::string objectPayload = BuildMzccObjectPayload(objectId, m_objectBytes);
    const uint64_t digest = ComputeMzccPayloadDigest(objectPayload);
    // The digest is carried in every datagram/segment and verified by the
    // requester after complete reassembly.
    if (m_segmentBytes > 0) {
        const uint32_t count = (m_objectBytes + m_segmentBytes - 1) / m_segmentBytes;
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t offset = i * m_segmentBytes;
            const uint32_t length = std::min(m_segmentBytes, m_objectBytes - offset);
            std::string segment = std::to_string(static_cast<int>(MSG_CONTENT_RESPONSE)) + "|" +
                payload.str() + "," + std::to_string(i) + "," + std::to_string(count) +
                "," + std::to_string(digest) + "|";
            segment.append(objectPayload, offset, length);
            Simulator::Schedule(MilliSeconds(12 * i), &MzccCacheApp::SendResponseSegment, this, destination, segment);
        }
        return;
    }
    std::string datagram = std::to_string(static_cast<int>(MSG_CONTENT_RESPONSE))
                         + "|" + payload.str() + "," + std::to_string(digest) + "|";
    datagram += objectPayload;
    Ptr<Packet> packet = Create<Packet>(
        reinterpret_cast<const uint8_t*>(datagram.data()), datagram.size());
    m_sendSocket->SendTo(packet, 0, InetSocketAddress(destination, MZCC_PORT));
}

void MzccCacheApp::SendResponseSegment(Ipv4Address destination, std::string datagram) {
    if (!m_sendSocket) return;
    Ptr<Packet> packet = Create<Packet>(reinterpret_cast<const uint8_t*>(datagram.data()), datagram.size());
    m_sendSocket->SendTo(packet, 0, InetSocketAddress(destination, MZCC_PORT));
}

void MzccCacheApp::PacketRequestTimeout(uint32_t requestId) {
    auto it = m_pendingPacketRequests.find(requestId);
    if (it == m_pendingPacketRequests.end()) return;
    const uint32_t objectId = it->second.objectId;
    const double elapsedMs =
        (Simulator::Now() - it->second.startedAt).GetSeconds() * 1000.0;
    if (it->second.peerAttempted) TracePacketEvent(requestId, objectId, "peer_timeout");
    else TracePacketEvent(requestId, objectId, "request_timeout");
    if (it->second.fallbackStarted) TracePacketEvent(requestId, objectId, "fallback_failed");
    TracePacketEvent(requestId, objectId, "terminal", UINT32_MAX, "", -1, "failed_timeout");
    m_pendingPacketRequests.erase(it);
    // A loss is NOT a cache hit or a successful server fetch.
    if (m_collectingStats) {
        ++m_stats.packetTimeouts;
        RecordRequest(objectId, false, false, elapsedMs);
    }
}

void MzccCacheApp::HandleReceive(Ptr<Socket> socket) {
    Ptr<Packet> packet;
    Address from;
    while ((packet = socket->RecvFrom(from))) {
        if (packet->GetSize() == 0 || packet->GetSize() > 60000) continue;
        std::string wire(packet->GetSize(), '\0');
        packet->CopyData(reinterpret_cast<uint8_t*>(&wire[0]), packet->GetSize());
        const auto sep = wire.find('|');
        if (sep == std::string::npos) continue;
        int type = 0;
        try { type = std::stoi(wire.substr(0, sep)); }
        catch (const std::exception&) { continue; }
        const auto headerEnd = wire.find('|', sep + 1);
        const std::string header = (headerEnd == std::string::npos)
            ? wire.substr(sep + 1)
            : wire.substr(sep + 1, headerEnd - sep - 1);
        std::istringstream stream(header);
        std::string field;
        std::vector<std::string> fields;
        while (std::getline(stream, field, ',')) {
            if (fields.size() >= 3 * m_K + 4) break;
            fields.push_back(field);
        }
        try {
            if (m_packetMode && type == MSG_CONTENT_REQUEST &&
                fields.size() == 5 && InetSocketAddress::IsMatchingType(from)) {
                const uint32_t requester = static_cast<uint32_t>(std::stoul(fields[0]));
                const uint32_t seq = static_cast<uint32_t>(std::stoul(fields[1]));
                const uint32_t objectId = static_cast<uint32_t>(std::stoul(fields[2]));
                const uint32_t zoneId = static_cast<uint32_t>(std::stoul(fields[3]));
                const uint32_t originRequest = static_cast<uint32_t>(std::stoul(fields[4]));
                if (requester == m_nodeIndex || objectId == 0 ||
                    objectId > m_catalogSize ||
                    originRequest > (m_singleResponder ? 3u : 1u) ||
                    (originRequest == 3 && !m_dropSelectedPeerResponse)) continue;
                if ((originRequest == 1) != m_contentOrigin) continue;
                // LRU/LFU are non-cooperative baselines: they may use their
                // own cache or fetch from the origin, but MUST NOT serve one
                // another via zone lookup. Otherwise the baselines receive
                // an unearned cooperative advantage.
                const bool cooperative =
                    (m_policy == POLICY_MZCC_LRU ||
                     m_policy == POLICY_MZCC_LFU ||
                     m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR ||
                     m_policy == POLICY_ZC_BASELINE ||
                     m_policy == POLICY_DISCOVERY ||
                     m_policy == POLICY_CACHE_DATA ||
                     m_policy == POLICY_CACHE_PATH ||
                     m_policy == POLICY_HYBRID_CACHE);
                const bool distributedOneHop = (m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR || m_noZC);
                const bool cacheHit = originRequest != 1 && cooperative && m_packetCooperation &&
                    (zoneId == m_zoneId || distributedOneHop) && IsCached(objectId);
                if (originRequest == 3 && cacheHit && m_dropSelectedPeerResponse) {
                    ++m_stats.injectedPeerResponseDrops;
                    continue;
                }
                if (m_singleResponder && originRequest == 0) {
                    if (cacheHit && m_sendSocket) {
                        std::ostringstream offer;
                        offer << requester << "," << seq << "," << objectId;
                        SendMessage(m_sendSocket, InetSocketAddress::ConvertFrom(from).GetIpv4(), MZCC_PORT, MSG_CACHE_OFFER, offer.str());
                    }
                    continue;
                }
                if (cacheHit || m_contentOrigin) {
                    const auto destination = InetSocketAddress::ConvertFrom(from).GetIpv4();
                    // A cached neighbor gets first opportunity to respond.
                    // The catalog origin is the explicit fallback source.
                    Simulator::Schedule(cacheHit ? MilliSeconds(0) : MilliSeconds(40),
                        &MzccCacheApp::SendPacketResponse, this, destination,
                        requester, seq, objectId, cacheHit);
                }
            } else if (m_packetMode && m_singleResponder && type == MSG_CACHE_OFFER &&
                       fields.size() == 3 && InetSocketAddress::IsMatchingType(from)) {
                const uint32_t requester = static_cast<uint32_t>(std::stoul(fields[0]));
                const uint32_t seq = static_cast<uint32_t>(std::stoul(fields[1]));
                const uint32_t objectId = static_cast<uint32_t>(std::stoul(fields[2]));
                auto it = m_pendingPacketRequests.find(seq);
                if (requester != m_nodeIndex || it == m_pendingPacketRequests.end() ||
                    it->second.objectId != objectId || it->second.selectionDone) continue;
                const auto source = InetSocketAddress::ConvertFrom(from).GetIpv4();
                if (source != m_contentOriginAddress) it->second.offers.insert(source);
            } else if (m_packetMode && type == MSG_CONTENT_RESPONSE &&
                       fields.size() == (m_segmentBytes ? 7u : 5u)) {
                const uint32_t requester = static_cast<uint32_t>(std::stoul(fields[0]));
                const uint32_t seq = static_cast<uint32_t>(std::stoul(fields[1]));
                const uint32_t objectId = static_cast<uint32_t>(std::stoul(fields[2]));
                const uint32_t cacheFlag = static_cast<uint32_t>(std::stoul(fields[3]));
                if (requester != m_nodeIndex || cacheFlag > 1 ||
                    !InetSocketAddress::IsMatchingType(from)) continue;
                // Reject truncated payloads: a bare response header is not
                // evidence that object contents were delivered.
                const auto dataStart = wire.find('|', sep + 1);
                if (dataStart == std::string::npos) continue;
                const Ipv4Address source =
                    InetSocketAddress::ConvertFrom(from).GetIpv4();
                if (cacheFlag == 0 && source != m_contentOriginAddress) continue;
                auto pending = m_pendingPacketRequests.find(seq);
                if (pending == m_pendingPacketRequests.end() ||
                    pending->second.objectId != objectId) continue;
                if (m_singleResponder && ((cacheFlag == 1 &&
                    pending->second.acceptedResponders.count(source) == 0) ||
                    (cacheFlag == 0 && !pending->second.originSent))) continue;

                const uint64_t advertisedDigest = std::stoull(fields[m_segmentBytes ? 6 : 4]);
                std::string receivedPayload;
                if (m_segmentBytes) {
                    const uint32_t index = static_cast<uint32_t>(std::stoul(fields[4]));
                    const uint32_t count = static_cast<uint32_t>(std::stoul(fields[5]));
                    const uint32_t expected = (m_objectBytes + m_segmentBytes - 1) / m_segmentBytes;
                    if (count != expected || index >= count) continue;
                    const uint32_t expectedLength =
                        std::min(m_segmentBytes, m_objectBytes - index * m_segmentBytes);
                    if (wire.size() - dataStart - 1 != expectedLength) continue;
                    const auto responseKey = std::make_pair(source, cacheFlag);
                    auto& digestBySource = pending->second.segmentDigests;
                    auto digestIt = digestBySource.find(responseKey);
                    if (digestIt != digestBySource.end() && digestIt->second != advertisedDigest) continue;
                    digestBySource[responseKey] = advertisedDigest;
                    const std::string segmentPayload = wire.substr(dataStart + 1);
                    auto& payloads = pending->second.segmentPayloads[responseKey];
                    auto existing = payloads.find(index);
                    if (existing != payloads.end() && existing->second != segmentPayload) continue;
                    payloads[index] = segmentPayload;
                    auto& received = pending->second.segments[responseKey];
                    received.insert(index);
                    if (received.size() != count) continue;
                    receivedPayload.reserve(m_objectBytes);
                    for (uint32_t part = 0; part < count; ++part) {
                        auto segmentIt = payloads.find(part);
                        if (segmentIt == payloads.end()) {
                            receivedPayload.clear();
                            break;
                        }
                        receivedPayload += segmentIt->second;
                    }
                    if (receivedPayload.size() != m_objectBytes) continue;
                } else {
                    if (wire.size() - dataStart - 1 != m_objectBytes) continue;
                    receivedPayload = wire.substr(dataStart + 1);
                }
                const uint64_t expectedObjectDigest =
                    ComputeMzccPayloadDigest(BuildMzccObjectPayload(objectId, m_objectBytes));
                const bool payloadHashValid =
                    ComputeMzccPayloadDigest(receivedPayload) == advertisedDigest &&
                    advertisedDigest == expectedObjectDigest;
                if (!payloadHashValid) continue;
                const double elapsedMs =
                    (Simulator::Now() - pending->second.startedAt).GetSeconds() * 1000.0;
                const bool targetedResponse = source == pending->second.targetedAddress;
                const bool peerResponse = (cacheFlag == 1);
                TracePacketEvent(seq, objectId, peerResponse ? "peer_response_received" : "origin_response_received",
                                 UINT32_MAX, MzccIpv4ToString(source), payloadHashValid ? 1 : 0);
                TracePacketEvent(seq, objectId, "terminal", UINT32_MAX, MzccIpv4ToString(source), payloadHashValid ? 1 : 0,
                                 peerResponse ? "peer_delivered" : "origin_delivered");
                pending->second.timeout.Cancel();
                m_pendingPacketRequests.erase(pending);
                InsertIntoCache(objectId);
                if (m_collectingStats) {
                    ++m_stats.packetResponses;
                    if (m_policy == POLICY_MZCC_DZAR &&
                        targetedResponse)
                        ++m_stats.dzarTargetedResponses;
                    m_stats.totalPacketRttMs += elapsedMs;
                    RecordRequest(objectId, cacheFlag == 1, false, elapsedMs);
                }
            } else if (type == MSG_ZCDI_BEACON && fields.size() >= 3) {
                uint32_t sender = static_cast<uint32_t>(std::stoul(fields[0]));
                uint32_t zone = static_cast<uint32_t>(std::stoul(fields[1]));
                uint32_t count = static_cast<uint32_t>(std::stoul(fields[2]));
                if (sender == m_nodeIndex ||
                    (!(m_noZC || m_policy == POLICY_MZCC_1H || m_policy == POLICY_MZCC_DZAR) && zone != m_zoneId) ||
                    count > m_K || fields.size() != 3 + 3 * count) continue;
                std::vector<std::tuple<uint32_t,uint32_t,uint32_t>> entries;
                for (uint32_t i = 0; i < count; ++i) {
                    const size_t j = 3 + 3 * i;
                    entries.emplace_back(static_cast<uint32_t>(std::stoul(fields[j])),
                                         static_cast<uint32_t>(std::stoul(fields[j + 1])),
                                         static_cast<uint32_t>(std::stoul(fields[j + 2])));
                }
                const double seenAt = Simulator::Now().GetSeconds();
                UpdateZcdiFromBeacon(sender, entries, seenAt);
                if (m_policy == POLICY_MZCC_DZAR && InetSocketAddress::IsMatchingType(from)) {
                    const Ipv4Address senderAddress = InetSocketAddress::ConvertFrom(from).GetIpv4();
                    for (const auto& entry : entries) {
                        const uint32_t object = std::get<0>(entry);
                        const uint32_t holder = std::get<1>(entry);
                        if (object > 0 && object <= m_catalogSize && holder == sender &&
                            std::get<2>(entry) > 0) {
                            m_holderCandidates[object][sender] =
                                HolderCandidate{sender, senderAddress, seenAt};
                        }
                    }
                }
            } else if ((type == MSG_ZC_ANNOUNCE || type == MSG_ZC_HEARTBEAT) &&
                       fields.size() == 3) {
                const bool needsZc = !m_noZC && (m_policy == POLICY_MZCC_LRU ||
                    m_policy == POLICY_MZCC_LFU || m_policy == POLICY_ZC_BASELINE);
                if (!needsZc || std::stoul(fields[1]) != m_zoneId) continue;
                HandleZcAnnounce(static_cast<uint32_t>(std::stoul(fields[0])),
                                 std::stod(fields[2]));
            }
        } catch (const std::exception&) {
            NS_LOG_WARN("Ignoring malformed MZCC packet at node " << m_nodeIndex);
        }
    }
}

void MzccCacheApp::SendMessage(Ptr<Socket> socket, Ipv4Address dest,
                                uint16_t port, MzccMsgType type,
                                const std::string& payload) {
    std::string fullMsg = std::to_string((int)type) + "|" + payload;
    Ptr<Packet> packet = Create<Packet>(
        (const uint8_t*)fullMsg.c_str(), fullMsg.size());
    const int sent = socket->SendTo(packet, 0, InetSocketAddress(dest, port));
    if (sent >= 0 && m_collectingStats) {
        ++m_stats.measuredUdpControlDatagrams;
        m_stats.measuredUdpControlAppBytes += static_cast<uint64_t>(sent);
    }
}

void MzccCacheApp::BroadcastMessage(MzccMsgType type,
                                     const std::string& payload,
                                     uint16_t port) {
    if (!m_sendSocket) return;
    std::string fullMsg = std::to_string((int)type) + "|" + payload;
    Ptr<Packet> packet = Create<Packet>(
        (const uint8_t*)fullMsg.c_str(), fullMsg.size());
    const int sent = m_sendSocket->SendTo(packet, 0,
        InetSocketAddress(Ipv4Address("255.255.255.255"), port));
    if (sent >= 0 && m_collectingStats) {
        ++m_stats.measuredUdpControlDatagrams;
        m_stats.measuredUdpControlAppBytes += static_cast<uint64_t>(sent);
    }
}

// ============================================================
// Statistics
// ============================================================
void MzccCacheApp::StartCollectingStats(void) {
    m_collectingStats = true;
    m_stats.startCollectionTime = Simulator::Now().GetSeconds();

    // C5: Enable ZHR time-series for E11 failure scenarios
    if (m_zcFailureTime > 0) {
        LogZhrSample(Simulator::Now().GetSeconds());
    }
}

void MzccCacheApp::RecordRequest(uint32_t objectId, bool zoneHit,
                                  bool localHit, double latencyMs) {
    if (!m_collectingStats) return;

    m_stats.totalRequests++;
    if (zoneHit) m_stats.zoneHits++;
    if (localHit) {
        m_stats.localHits++;
    } else if (zoneHit) {
        m_stats.neighborHits++;
    } else {
        m_stats.cacheMisses++;
    }
    m_stats.totalLatencyMs += latencyMs;
    m_stats.minLatencyMs    = std::min(m_stats.minLatencyMs, latencyMs);
    m_stats.maxLatencyMs    = std::max(m_stats.maxLatencyMs, latencyMs);
    m_stats.latencySamples.push_back(latencyMs);
}

void MzccCacheApp::FinalizeStats(double stopTime) {
    m_stats.stopCollectionTime = stopTime;
    m_stats.zcdiStaleness      = ComputeZcdiStaleness();

    // C5: Finalize total control overhead
    // Discovery and election bytes were already accounted for at send time.
    // Do not add them twice during finalization.

    NS_LOG_INFO("Node " << m_nodeIndex << " FINAL STATS:");
    NS_LOG_INFO("  ZHR = " << std::fixed << std::setprecision(4)
                << m_stats.GetZHR() * 100.0 << "%");
    NS_LOG_INFO("  Mean Latency   = " << m_stats.GetMeanLatencyMs() << " ms");
    NS_LOG_INFO("  ZCDI Payload   = " << m_stats.GetZcdiPayloadBps() << " B/s");
    NS_LOG_INFO("  MAC Overhead   = " << m_stats.GetMacOverheadBps() << " B/s");
    NS_LOG_INFO("  Total Overhead = " << m_stats.GetTotalOverheadBps() << " B/s");
    NS_LOG_INFO("  ZC Elections   = " << m_stats.zcElections);
    NS_LOG_INFO("  Recovery time  = " << m_stats.GetRecoveryTimeMs() << " ms");
    NS_LOG_INFO("  Total Requests = " << m_stats.totalRequests);
}

} // namespace ns3
