/* ==========================================================================
 * MZCC NS-3.40 Cache Application — Complete Implementation (Revised v2)
 * File: mzcc-cache-app.h
 * Authors: Mounir Benmalek, Abdelouahab Attia
 *          LMSE Laboratory, University Mohamed El Bachir El Ibrahimi
 *          Bordj Bou Arreridj 34000, Algeria
 *
 * Revision v2 — Five corrections for rank-A publication:
 *   C1: ZCDI entry extended to 10 B (+ Holder_ID field)
 *   C2: Cooperative baseline policies (CacheData, CachePath, HybridCache, ZCBaseline)
 *   C3: Rank-percentile normalization of U(c) in eviction scoring
 *   C4: MZCC-1H mode (ZC-free, fully distributed)
 *   C5: Complete overhead accounting (MAC, retx, HMAC, election)
 * ========================================================================== */

#ifndef MZCC_CACHE_APP_H
#define MZCC_CACHE_APP_H

#include "ns3/application.h"
#include "ns3/event-id.h"
#include "ns3/ipv4-address.h"
#include "ns3/nstime.h"
#include "ns3/ipv4.h"
#include "ns3/olsr-routing-protocol.h"
#include "ns3/ptr.h"
#include "ns3/random-variable-stream.h"
#include "ns3/socket.h"
#include "ns3/traced-callback.h"
#include "ns3/uinteger.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <fstream>
#include <limits>
#include <list>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ns3
{

// ============================================================
// Constants
// ============================================================
static const uint16_t MZCC_PORT           = 9999;   // MZCC application port
static const uint16_t MZCC_BEACON_PORT    = 9998;   // ZCDI beacon port
static const uint16_t MZCC_DISCOVERY_PORT = 9997;   // Discovery flooding port

// C5: Physical-layer overhead constants (802.11b)
static const double   MAC_OVERHEAD_RATIO  = 0.15;   // SIFS+DIFS+ACK ≈ 15% of payload
static const double   MAC_LOSS_RATE       = 0.032;  // assumed packet-loss ratio used only in analytical overhead estimate
static const uint32_t HMAC_SHA256_BYTES   = 8;      // HMAC-SHA256 tag per TLV

// ============================================================
// Message types for MZCC protocol
// ============================================================
enum MzccMsgType {
    MSG_CONTENT_REQUEST  = 1,
    MSG_CONTENT_RESPONSE = 2,
    MSG_ZCDI_BEACON      = 3,
    MSG_ZC_ELECTION      = 4,
    MSG_ZC_ANNOUNCE      = 5,
    MSG_DISCOVERY_QUERY  = 6,
    MSG_DISCOVERY_REPLY  = 7,
    MSG_ZC_HEARTBEAT     = 8,
    MSG_ZC_FAILURE_NOTIF = 9,
    // C2: Cooperative baseline messages
    MSG_COOP_DATA_FWD    = 10,  // CacheData: data forwarding notification
    MSG_COOP_PATH_FWD    = 11,  // CachePath: path caching notification
    MSG_CACHE_OFFER      = 13,
    MSG_ZONE_QUERY       = 12   // ZCBaseline: 1-hop zone query
};

// ============================================================
// Caching policies (extended for C2)
// ============================================================
enum CachePolicy {
    // Original policies
    POLICY_LRU           = 0,
    POLICY_LFU           = 1,
    POLICY_MZCC_LRU      = 2,
    POLICY_MZCC_LFU      = 3,
    POLICY_DISCOVERY     = 4,
    // C2: Cooperative baselines (Yin & Cao, INFOCOM 2004; Tang et al., 2005)
    POLICY_CACHE_DATA    = 5,   // Cache data objects in transit
    POLICY_CACHE_PATH    = 6,   // Cache path (pointer) to data holder
    POLICY_HYBRID_CACHE  = 7,   // CacheData + CachePath combined
    POLICY_ZC_BASELINE   = 8,   // Zone cooperative: 1-hop neighbor search
    // C4: MZCC without Zone Coordinator
    POLICY_MZCC_1H       = 9,   // MZCC-1H: direct neighbor ZCDI, no ZC aggregation
    POLICY_MZCC_DZAR     = 10   // Distributed ZCDI-assisted targeted lookup with discovery fallback
};

// ============================================================
// C1: ZCDI Entry — extended to 10 bytes
// Format per entry:
//   Data_ID     : 4 B   (object identifier)
//   Holder_ID   : 2 B   ← NEW (node currently holding the object)
//   Util_Score  : 2 B   (encoded distinctRequesters, 0..65535)
//   Access_Freq : 2 B   (encoded normalized score, 0..65535)
// Total per entry: 10 B  →  Ω_ZCDI = (5×10 + 7) / 2 = 28.5 B/s per node
// ============================================================
struct ZcdiEntry {
    uint32_t objectId;           // Content object ID d ∈ D
    uint32_t holderId;           // C1: ID of node currently holding the object
    uint32_t distinctRequesters; // |{u' ∈ z : ∃t ∈ [t_now-W, t_now] s.t. u' req'd d}|
    double   lastUpdateTime;     // Timestamp of last ZCDI update (for staleness)
    double   normalizedScore;    // phi(Uz) = Uz / nz, in [0,1]

    ZcdiEntry()
        : objectId(0), holderId(UINT32_MAX),
          distinctRequesters(0), lastUpdateTime(0.0), normalizedScore(0.0) {}

    ZcdiEntry(uint32_t id, uint32_t holder, uint32_t req, double t)
        : objectId(id), holderId(holder), distinctRequesters(req),
          lastUpdateTime(t), normalizedScore(0.0) {}
};

// ============================================================
// Cache Entry: per-object cached state
// ============================================================
struct CacheEntry {
    uint32_t objectId;
    double   insertTime;
    double   lastAccessTime;
    uint32_t accessCount;
    double   localScore;
    double   mzccScore;

    CacheEntry()
        : objectId(0), insertTime(0.0),
          lastAccessTime(0.0), accessCount(0),
          localScore(0.0), mzccScore(0.0) {}
};

// ============================================================
// C2: Path cache entry (CachePath / HybridCache)
// ============================================================
struct PathCacheEntry {
    uint32_t objectId;
    uint32_t holderId;    // Node that holds the object
    double   insertTime;
    double   ttl;         // Time-to-live (seconds)

    PathCacheEntry()
        : objectId(0), holderId(UINT32_MAX), insertTime(0.0), ttl(30.0) {}
    PathCacheEntry(uint32_t obj, uint32_t holder, double t, double ttlSec = 30.0)
        : objectId(obj), holderId(holder), insertTime(t), ttl(ttlSec) {}

    bool IsExpired(double now) const { return (now - insertTime) > ttl; }
};

// ============================================================
// Request record for ZCDI sliding window
// ============================================================
struct RequestRecord {
    uint32_t nodeId;
    uint32_t objectId;
    double   timestamp;

    RequestRecord(uint32_t n, uint32_t o, double t)
        : nodeId(n), objectId(o), timestamp(t) {}
};

// ============================================================
// C5: Extended Statistics collector
// ============================================================
struct MzccStats {
    // Cache performance
    uint64_t totalRequests;
    uint64_t zoneHits;
    uint64_t localHits;
    uint64_t neighborHits;
    uint64_t cacheMisses;
    uint64_t packetResponses;  // delivered UDP object responses
    uint64_t packetTimeouts;   // requests with no delivered data in 2 seconds
    uint64_t dzarTargetedRequests;
    uint64_t dzarFallbacks;
    uint64_t dzarNoCandidateFallbacks;
    uint64_t dzarGraceTimeoutFallbacks;
    uint64_t dzarTargetedResponses;
    uint64_t evictionDecisions = 0;
    uint64_t evictionDiffLru = 0;
    uint64_t evictionCandidateCount = 0;
    uint64_t evictionPositiveZcdi = 0;
    uint64_t evictionMinZoneTies = 0;
    uint64_t nativeZcdiReceived; // fresh native HELLO reports decoded after warmup
    double totalPacketRttMs;   // successful packet transactions only
    double totalDecisionLatencyMs; // request arrival to local targeted/fallback decision
    double totalGraceWaitMs;       // targeted request to grace-timeout fallback
    double totalPostDispatchMs;    // dispatch (targeted/fallback) to complete response
    uint64_t decisionLatencySamples;
    uint64_t graceWaitSamples;
    uint64_t postDispatchSamples;
    double totalTargetedResponseRttMs;
    double totalFallbackCacheResponseRttMs;
    double totalOriginResponseRttMs;
    uint64_t targetedResponseSamples;
    uint64_t fallbackCacheResponseSamples;
    uint64_t originResponseSamples;
    uint64_t candidateExpiredRejections;
    uint64_t candidateNonSymmetricRejections;

    // Latency (milliseconds)
    double   totalLatencyMs;
    double   minLatencyMs;
    double   maxLatencyMs;
    std::vector<double> latencySamples;

    // C5: Complete overhead breakdown (bytes sent for signaling)
    uint64_t zcdiBeaconBytes;      // ZCDI TLV payload bytes (raw)
    uint64_t macOverheadBytes;     // MAC layer overhead (SIFS+DIFS+ACK ≈ 15%)
    uint64_t retransmissionBytes;  // MAC retransmissions (p_loss / (1 - p_loss))
    uint64_t hmacBytes;            // HMAC-SHA256 tag (8 B per TLV)
    uint64_t zcElectionBytes;      // ZC election TC messages
    uint64_t discoveryBytes;       // Discovery flooding bytes
    uint64_t olsrBytes;            // Native OLSR bytes (approx)
    uint64_t totalControlBytes;    // Legacy analytical estimate; not a wire measurement
    uint64_t measuredUdpControlAppBytes; // Successful MZCC UDP control SendTo payload bytes
    uint64_t measuredUdpControlDatagrams; // Successful MZCC UDP control SendTo datagrams

    // ZC coordination
    uint32_t zcElections;
    uint32_t zcFailures; // heartbeat-loss detections, not injected failures
    uint32_t zcInjectedFailures;
    double   recoveryTimeMs;
    double   zcdiStaleness;
    double   zcFailureDetectedAt;  // C5: time when failure was detected
    double   zcRecoveredAt;        // C5: time when new ZC was elected

    // Timing
    double   startCollectionTime;
    double   stopCollectionTime;

    MzccStats()
        : totalRequests(0), zoneHits(0), localHits(0),
          neighborHits(0), cacheMisses(0), packetResponses(0),
          packetTimeouts(0), dzarTargetedRequests(0), dzarFallbacks(0),
          dzarNoCandidateFallbacks(0), dzarGraceTimeoutFallbacks(0),
          dzarTargetedResponses(0), nativeZcdiReceived(0), totalPacketRttMs(0.0),
          totalDecisionLatencyMs(0.0), totalGraceWaitMs(0.0),
          totalPostDispatchMs(0.0), decisionLatencySamples(0),
          graceWaitSamples(0), postDispatchSamples(0),
          totalTargetedResponseRttMs(0.0), totalFallbackCacheResponseRttMs(0.0),
          totalOriginResponseRttMs(0.0), targetedResponseSamples(0),
          fallbackCacheResponseSamples(0), originResponseSamples(0),
          candidateExpiredRejections(0), candidateNonSymmetricRejections(0),
          totalLatencyMs(0.0), minLatencyMs(1e9), maxLatencyMs(0.0),
          zcdiBeaconBytes(0), macOverheadBytes(0), retransmissionBytes(0),
          hmacBytes(0), zcElectionBytes(0), discoveryBytes(0),
          olsrBytes(0), totalControlBytes(0),
          measuredUdpControlAppBytes(0), measuredUdpControlDatagrams(0),
          zcElections(0), zcFailures(0), zcInjectedFailures(0),
          recoveryTimeMs(-1.0), zcdiStaleness(0.0),
          zcFailureDetectedAt(-1.0), zcRecoveredAt(-1.0),
          startCollectionTime(0.0), stopCollectionTime(0.0) {}

    double GetZHR() const {
        return (totalRequests > 0) ?
               (double)zoneHits / (double)totalRequests : 0.0;
    }

    double GetGlobalHitRatio() const {
        return (totalRequests > 0) ?
               (double)(localHits + neighborHits) / (double)totalRequests : 0.0;
    }

    double GetMeanLatencyMs() const {
        return (totalRequests > 0) ?
               totalLatencyMs / (double)totalRequests : 0.0;
    }

    double GetStdLatencyMs() const {
        if (latencySamples.size() < 2) return 0.0;
        double mean = GetMeanLatencyMs();
        double variance = 0.0;
        for (double l : latencySamples) variance += (l - mean) * (l - mean);
        return std::sqrt(variance / (latencySamples.size() - 1));
    }

    double GetActiveDuration() const {
        return stopCollectionTime - startCollectionTime;
    }

    // C5: Raw ZCDI payload overhead (B/s per node)
    double GetZcdiPayloadBps() const {
        double dur = GetActiveDuration();
        return (dur > 0) ? (double)zcdiBeaconBytes / dur : 0.0;
    }

    // C5: MAC overhead (B/s per node)
    double GetMacOverheadBps() const {
        double dur = GetActiveDuration();
        return (dur > 0) ? (double)macOverheadBytes / dur : 0.0;
    }

    // C5: Total MZCC control overhead (B/s per node)
    double GetTotalOverheadBps() const {
        double dur = GetActiveDuration();
        return (dur > 0) ? (double)totalControlBytes / dur : 0.0;
    }

    double GetDiscoveryOverheadBps() const {
        double dur = GetActiveDuration();
        return (dur > 0) ? (double)discoveryBytes / dur : 0.0;
    }

    // C5: Recovery time (ms), -1 if no failure
    double GetRecoveryTimeMs() const {
        if (zcFailureDetectedAt < 0 || zcRecoveredAt < 0) return -1.0;
        return (zcRecoveredAt - zcFailureDetectedAt) * 1000.0;
    }
};

// ============================================================
// MzccCacheApp — Main Application Class
// ============================================================
class MzccCacheApp : public Application
{
public:
    static TypeId GetTypeId(void);
    MzccCacheApp();
    virtual ~MzccCacheApp();

    // --------------------------------------------------------
    // Configuration setters
    // --------------------------------------------------------
    void SetPolicy(CachePolicy policy)      { m_policy = policy; }
    void SetAlpha(double alpha)             { m_alpha = alpha; }
    void SetAdaptiveDegree(uint32_t mode)   { m_adaptiveDegree = mode; }
    void SetZcdiVariant(uint32_t mode)      { m_zcdiVariant = mode; }
    void SetFactorialControls(bool lfu, bool coop) { m_oneHopLfu = lfu; m_packetCooperation = coop; }
    void SetSlidingWindow(double W)         { m_W = W; }
    void SetTopK(uint32_t K)               { m_K = K; }
    void SetCatalogSize(uint32_t P)        { m_catalogSize = P; }
    void SetCacheSize(uint32_t C)          { m_cacheSize = C; }
    void SetZipfBeta(double beta)          { m_zipfBeta = beta; }
    void SetRequestRate(double rate)       { m_requestRate = rate; }
    void SetNodeIndex(uint32_t idx)        { m_nodeIndex = idx; }
    void SetZoneId(uint32_t zoneId)        { m_zoneId = zoneId; }
    void SetZoneSize(uint32_t nz)          { m_zoneSize = nz; }
    void SetHelloInterval(double T)        { m_helloInterval = T; }
    void SetHysteresis(double theta)       { m_theta = theta; }
    void SetWarmupTime(double warmup)      { m_warmupTime = warmup; }
    void SetZcFailureTime(double t)        { m_zcFailureTime = t; }
    void SetNeighborSet(std::vector<uint32_t> neighbors)
                                           { m_neighborSet = neighbors; }
    // C4: Enable ZC-free mode (MZCC-1H)
    void SetNoZC(bool noZc)               { m_noZC = noZc; }
    void SetLinkAwareDzar(bool enabled)    { m_linkAwareDzar = enabled; }
    void SetDzarGraceMs(uint32_t graceMs)   { m_dzarGraceMs = graceMs; }
    void SetAdaptiveDzarGrace(bool enabled) { m_adaptiveDzarGrace = enabled; }
    void SetTemporalZcdiAggregation(bool enabled) { m_temporalZcdiAggregation = enabled; }
    void SetPrioritizeHolderAdvertisements(bool enabled) { m_prioritizeHolderAdvertisements = enabled; }
    void SetPacketMode(bool enabled)       { m_packetMode = enabled; }
    void SetContentOrigin(bool origin)     { m_contentOrigin = origin; }
    void SetObjectBytes(uint32_t bytes)    { m_objectBytes = bytes; }
    void SetSegmentBytes(uint32_t bytes) { m_segmentBytes = bytes; }
    void SetSingleResponder(bool enabled) { m_singleResponder = enabled; }
    void SetNativeHelloZcdi(bool enabled) { m_nativeHelloZcdi = enabled; }
    void SetOlsrRouting(Ptr<olsr::RoutingProtocol> olsr) { m_olsrRouting = olsr; }
    void SetOriginAddress(Ipv4Address ip)   { m_contentOriginAddress = ip; }
    void SetZonePeerAddresses(const std::vector<Ipv4Address>& peers) { m_zonePeerAddresses = peers; }
    // C2: Set neighbor app pointers (for zone query in baselines)
    void SetNeighborApps(std::vector<Ptr<MzccCacheApp>> apps)
                                           { m_neighborApps = apps; }

    // --------------------------------------------------------
    // Statistics access
    // --------------------------------------------------------
    const MzccStats& GetStats() const      { return m_stats; }
    void FinalizeStats(double stopTime);

    // --------------------------------------------------------
    // ZCDI interface
    // --------------------------------------------------------
    // C1: Extended beacon now includes holderId in each entry
    void UpdateZcdiFromBeacon(uint32_t senderId,
                               const std::vector<std::tuple<uint32_t,uint32_t,uint32_t>>& topK,
                               double timestamp);

    bool     IsZoneCoordinator() const { return m_isZC; }
    void InjectCoordinatorFailure() { HandleZcFailure(); }
    double   GetScoreZC() const        { return m_scoreZC; }
    bool     IsCached(uint32_t objectId) const;

    // C2: Cooperative baseline hooks (called by neighbor apps)
    void NotifyDataForward(uint32_t objectId, uint32_t fromNodeId);
    void NotifyPathForward(uint32_t objectId, uint32_t holderId);
    bool SearchZoneCache(uint32_t objectId, uint32_t& holderId);

    // ZHR time-series for recovery curve (C5/E11)
    void LogZhrSample(double now);

protected:
    virtual void DoDispose(void);

private:
    // --------------------------------------------------------
    // ns-3 Application lifecycle
    // --------------------------------------------------------
    virtual void StartApplication(void);
    virtual void StopApplication(void);

    // --------------------------------------------------------
    // Content request generation (Zipf)
    // --------------------------------------------------------
    uint32_t SampleZipf();
    void     ScheduleNextRequest();
    void     HandleContentRequest(uint32_t objectId);

    // --------------------------------------------------------
    // Cache management
    // --------------------------------------------------------
    void     InsertIntoCache(uint32_t objectId);
    uint32_t SelectEvictionVictim();
    double   ComputeLocalScore(const CacheEntry& entry) const;
    // C3: Rank-percentile normalization helper
    double   ComputePercentileRank(double value,
                                    const std::vector<double>& values) const;
    void     UpdateCacheAccess(uint32_t objectId);

    // --------------------------------------------------------
    // C2: Cooperative baseline cache management
    // --------------------------------------------------------
    void     HandleCacheDataForward(uint32_t objectId);
    void     HandleCachePathForward(uint32_t objectId, uint32_t holderId);
    bool     LookupPathCache(uint32_t objectId, uint32_t& holderId);
    void     EvictExpiredPathEntries();

    // --------------------------------------------------------
    // ZCDI management
    // --------------------------------------------------------
    void     ScheduleZcdiBeacon();
    void     SendZcdiBeacon();
    void     AggregateZcdiFromRequest(uint32_t objectId);
    // C1: Returns (objectId, holderId, count) tuples
    std::vector<std::tuple<uint32_t,uint32_t,uint32_t>> GetTopKZcdi() const;
    double   GetNormalizedZcdi(uint32_t objectId) const;
    void     PurgeOldZcdiRecords();
    double   ComputeZcdiStaleness() const;

    // --------------------------------------------------------
    // C4: MZCC-1H neighbor ZCDI (ZC-free)
    // --------------------------------------------------------
    double   GetNormalizedZcdi1H(uint32_t objectId) const;

    // --------------------------------------------------------
    // ZC election
    // --------------------------------------------------------
    void     RunZcElection();
    double   ComputeScoreZC() const;
    void     HandleZcAnnounce(uint32_t announcerId, double score);
    void     HandleZcFailure();
    void     SendZcHeartbeat();
    void     SendZcControl(MzccMsgType type, const std::string& payload);

    // --------------------------------------------------------
    // Discovery baseline (E4)
    // --------------------------------------------------------
    void     SendDiscoveryQuery(uint32_t objectId);
    void     HandleDiscoveryQuery(uint32_t objectId, uint32_t queryerId);
    void     HandleDiscoveryReply(uint32_t objectId, double latency);

    // --------------------------------------------------------
    // Network I/O
    // --------------------------------------------------------
    void     PublishNativeZcdi();
    void     ReceiveNativeZcdi();
    void     SetupSockets();
    void     HandleReceive(Ptr<Socket> socket);
    void     BeginPacketRequest(uint32_t objectId);
    void     ForwardPacketRequestToOrigin(uint32_t requestId);
    void     SelectCacheResponder(uint32_t requestId);
    void     StartDiscoveryFallback(uint32_t requestId, bool noCandidate = false);
    void     SendPacketResponse(Ipv4Address destination, uint32_t requesterId,
                                uint32_t requestId, uint32_t objectId, bool cacheHit);
    void     SendResponseSegment(Ipv4Address destination, std::string datagram);
    void     PacketRequestTimeout(uint32_t requestId);
    void     SendMessage(Ptr<Socket> socket, Ipv4Address dest,
                         uint16_t port, MzccMsgType type,
                         const std::string& payload);
    void     BroadcastMessage(MzccMsgType type, const std::string& payload,
                               uint16_t port);

    // --------------------------------------------------------
    // Statistics
    // --------------------------------------------------------
    void     StartCollectingStats();
    void     RecordRequest(uint32_t objectId, bool zoneHit,
                           bool localHit, double latencyMs);
    void     ReportStats();

    // --------------------------------------------------------
    // Zipf helpers
    // --------------------------------------------------------
    void     BuildZipfCDF();
    std::vector<double> m_zipfCDF;

    // ============================================================
    // Member variables
    // ============================================================

    // Configuration
    CachePolicy  m_policy;
    double       m_alpha;
    uint32_t     m_adaptiveDegree = 0;
    bool m_oneHopLfu = false;
    bool m_packetCooperation = true;
    uint32_t     m_zcdiVariant = 0; // 0 legacy; 1 tie fix; 2 frequency; 3 frequency + known-copy penalty
    std::map<uint32_t, std::map<uint32_t,double>> m_neighborDemand;
    double       m_smoothedDegree = -1.0;
    double       m_degreeSampleTime = -1.0;
    double       m_W;
    uint32_t     m_K;
    uint32_t     m_catalogSize;
    uint32_t     m_cacheSize;
    double       m_zipfBeta;
    double       m_requestRate;
    uint32_t     m_nodeIndex;
    uint32_t     m_zoneId;
    uint32_t     m_zoneSize;
    double       m_helloInterval;
    double       m_theta;
    double       m_warmupTime;
    double       m_zcFailureTime;

    // C4: ZC-free flag (MZCC-1H mode)
    bool         m_noZC;
    bool         m_linkAwareDzar{false}; // E32: require a current symmetric OLSR neighbor before targeted lookup
    uint32_t     m_dzarGraceMs{350}; // E33: configurable targeted-response grace period in milliseconds
    bool         m_adaptiveDzarGrace{false}; // E34: adapt grace from local targeted-response RTT history
    double       m_targetedRttEwmaMs{500.0}; // E34: conservative startup estimate; 0.30 factor yields 150 ms
    bool         m_hasTargetedRttSample{false};
    bool         m_temporalZcdiAggregation{false}; // E36: process each HELLO update and smooth per-neighbor demand
    bool         m_prioritizeHolderAdvertisements{false}; // E37: advertise locally held objects before demand-only entries

    bool         m_packetMode;       // true: UDP content transactions with measured RTT
    bool         m_contentOrigin;    // origin server (node 0): authoritative catalog
    bool         m_singleResponder = false;
    uint32_t     m_segmentBytes = 0; // zero preserves original datagram transport
    uint32_t     m_objectBytes;      // payload bytes per successful response
    bool         m_nativeHelloZcdi; // native HELLO payload instead of separate beacon UDP
    Ptr<olsr::RoutingProtocol> m_olsrRouting;
    std::map<Ipv4Address, Time> m_lastNativeZcdiApplied;
    std::map<Ipv4Address, uint16_t> m_lastNativeZcdiSequence;

    Ipv4Address  m_contentOriginAddress;

    // Cache state
    std::list<CacheEntry>                                  m_cacheList;
    std::unordered_map<uint32_t,
        std::list<CacheEntry>::iterator>                   m_cacheMap;

    // C2: Path cache (CachePath / HybridCache)
    std::vector<PathCacheEntry>                            m_pathCache;

    // ZCDI state (Zone Coordinator maintains full table)
    // C1: Extended: objectId → (holderId, distinctRequesters)
    std::map<uint32_t, std::pair<uint32_t,uint32_t>>      m_zcdiTable;
    std::deque<RequestRecord>                              m_requestWindow;
    // Fresh aggregate ZCDI summaries advertised by one-hop zone coordinators.
    // Keyed by zone ID so overlapping zones remain independently visible.
    std::map<uint16_t, std::map<uint32_t, std::pair<uint32_t,uint32_t>>> m_neighborZoneZcdi;
    std::map<uint16_t, double>                              m_neighborZoneZcdiAt;

    // Node local request set
    std::set<uint32_t>                                     m_localRequests;
    double                                                 m_windowStart;

    // C4: MZCC-1H — per-neighbor Top-K storage
    // key: neighborId → vector of (objectId, holderId, count)
    std::map<uint32_t,
        std::vector<std::tuple<uint32_t,uint32_t,uint32_t>>>  m_neighborTopK;
    // Freshness of 1-hop beacon reports; receiver-time timestamps.
    std::map<uint32_t, double> m_neighborTopKReceivedAt;
    // Fresh one-hop holder advertisements used by the experimental DZAR policy.
    struct HolderCandidate {
        uint32_t nodeId;
        Ipv4Address address;
        double lastSeen;
    };
    std::map<uint32_t, std::map<uint32_t, HolderCandidate>> m_holderCandidates;

    // ZC coordination
    bool         m_isZC;
    double       m_scoreZC;
    uint32_t     m_currentZCId;
    double       m_currentZCScore;
    double       m_lastZCHeartbeat;
    uint32_t     m_missedHeartbeats;
    bool         m_zcFailed;
    double       m_zcFailureDetectedTime; // C5: when failure was first detected

    // Neighbor state
    std::vector<uint32_t>           m_neighborSet;
    std::vector<Ipv4Address>        m_zonePeerAddresses;
    std::map<uint32_t, double>      m_linkQuality;
    // C2: Direct pointers to neighbor app objects (zone internal)
    std::vector<Ptr<MzccCacheApp>>  m_neighborApps;

    // In-flight UDP request state, keyed by node-local request sequence.
    struct PendingPacketRequest {
        uint32_t objectId;
        Time startedAt;
        EventId timeout;
        std::set<Ipv4Address> offers;
        Ipv4Address selected = Ipv4Address::GetAny();
        Ipv4Address targetedAddress = Ipv4Address::GetAny();
        std::set<Ipv4Address> acceptedResponders;
        bool selectionDone = false;
        bool originSent = false;
        Time dispatchStartedAt;
        Time fallbackStartedAt;
        // Track each responder separately: never combine incomplete objects.
        std::map<std::pair<Ipv4Address, uint32_t>, std::set<uint32_t>> segments;
    };
    std::map<uint32_t, PendingPacketRequest> m_pendingPacketRequests;
    uint32_t m_nextPacketRequestId;

    // Sockets
    Ptr<Socket>  m_recvSocket;
    Ptr<Socket>  m_sendSocket;
    Ptr<Socket>  m_beaconSocket;
    Ptr<Socket>  m_discoverySocket;

    // Event handles
    EventId      m_requestEvent;
    EventId      m_beaconEvent;
    EventId      m_electionEvent;
    EventId      m_heartbeatEvent;
    uint32_t     m_zcHeartbeatCount = 0;
    EventId      m_statsEvent;
    EventId      m_failureEvent;
    EventId      m_zhrLogEvent; // C5: ZHR time-series logging

    // RNG
    Ptr<UniformRandomVariable>    m_uniformRv;
    Ptr<ExponentialRandomVariable> m_reqIntervalRv;

    // Statistics
    MzccStats    m_stats;
    bool         m_collectingStats;

    // ZHR time-series output (C5, for E11 recovery curve)
    std::ofstream* m_zhrLog;

    // Byte counters
    uint64_t     m_beaconBytesSent;
    uint64_t     m_discoveryBytesSent;
    uint64_t     m_electionBytesSent;
};

} // namespace ns3

#endif // MZCC_CACHE_APP_H
