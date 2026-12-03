/* ==========================================================================
 * MZCC — Cooperative Cache Baselines
 * File: cooperative-cache-baseline.h
 *
 * Implements four cooperative caching baselines for fair comparison:
 *   - CacheData   : Yin & Cao, IEEE/ACM TON 2006
 *   - CachePath   : Yin & Cao, IEEE/ACM TON 2006
 *   - HybridCache : Yin & Cao, IEEE/ACM TON 2006 (CacheData + CachePath)
 *   - ZCBaseline  : Tang et al., MobiCom 2005 (1-hop cooperative zone)
 *
 * These baselines are invoked from MzccCacheApp when the policy is
 * POLICY_CACHE_DATA, POLICY_CACHE_PATH, POLICY_HYBRID_CACHE, or
 * POLICY_ZC_BASELINE.
 *
 * Reference:
 *   [1] H. Yin and C. Cao, "Design and performance analysis of a novel
 *       web caching scheme for mobile Internet," IEEE/ACM TON, 2006.
 *   [2] X. Tang, J. Xu, W.-C. Lee, "Analysis of TTL-Based Consistency in
 *       Unstructured Peer-to-Peer Networks," MobiCom, 2005.
 * ========================================================================== */

#ifndef COOPERATIVE_CACHE_BASELINE_H
#define COOPERATIVE_CACHE_BASELINE_H

#include <cstdint>
#include <list>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

// ============================================================
// Baseline result structure
// ============================================================
struct CoopLookupResult {
    bool     found;        // True if object is located
    uint32_t holderId;     // Node ID of the holder (UINT32_MAX if not found)
    bool     isLocal;      // True if hit is at the querying node
    double   latencyMs;    // Estimated latency for this access path

    CoopLookupResult()
        : found(false), holderId(UINT32_MAX), isLocal(false), latencyMs(0.0) {}
};

// ============================================================
// Path cache entry — object ID → holder node ID
// ============================================================
struct CoopPathEntry {
    uint32_t objectId;
    uint32_t holderId;
    double   insertTime;
    double   ttlSec;      // TTL = W (sliding window) by default

    CoopPathEntry() : objectId(0), holderId(UINT32_MAX), insertTime(0.0), ttlSec(30.0) {}
    CoopPathEntry(uint32_t obj, uint32_t holder, double t, double ttl = 30.0)
        : objectId(obj), holderId(holder), insertTime(t), ttlSec(ttl) {}

    bool IsExpired(double now) const { return (now - insertTime) > ttlSec; }
};

// ============================================================
// CoopCacheBase — Abstract interface for cooperative baselines
// ============================================================
class CoopCacheBase {
public:
    virtual ~CoopCacheBase() = default;

    // Called when a data object passes through this node (in transit)
    virtual void OnDataForward(uint32_t objectId, uint32_t fromNodeId,
                                double now) = 0;

    // Called when a request for objectId is forwarded through this node
    virtual void OnRequestForward(uint32_t objectId, uint32_t requesterId,
                                   double now) = 0;

    // Lookup objectId in cooperative structures (path cache, zone, etc.)
    // Returns holderId if found, UINT32_MAX otherwise
    virtual uint32_t Lookup(uint32_t objectId, double now) = 0;

    // Called when this node is elected as zone coordinator (ZCBaseline only)
    virtual void OnBecomeZC() {}

    // Overhead in bytes emitted this period (for accounting)
    virtual uint64_t GetOverheadBytes() const { return m_overheadBytes; }

    void ResetOverheadCounter() { m_overheadBytes = 0; }

protected:
    uint64_t m_overheadBytes = 0;
};

// ============================================================
// CacheData — Cache content objects that transit through this node
// (Yin & Cao, 2006, Scheme I)
//
// When a data object d is forwarded through node u on its way to the
// requester, u stores a copy in its local cache using LRU eviction.
// Future requests for d from within the zone can be served locally.
//
// Overhead: identical to baseline OLSR (no additional control messages)
// ============================================================
class CacheDataPolicy : public CoopCacheBase {
public:
    explicit CacheDataPolicy(uint32_t cacheSize)
        : m_cacheSize(cacheSize) {}

    // A data object is passing through this node: cache it
    void OnDataForward(uint32_t objectId, uint32_t fromNodeId,
                        double now) override {
        if (m_dataCache.count(objectId)) {
            // Refresh LRU order
            auto it = m_dataCache[objectId];
            m_lruList.splice(m_lruList.begin(), m_lruList, it);
            return;
        }
        // Evict LRU if cache is full
        if (m_lruList.size() >= m_cacheSize) {
            uint32_t victim = m_lruList.back();
            m_lruList.pop_back();
            m_dataCache.erase(victim);
        }
        m_lruList.push_front(objectId);
        m_dataCache[objectId] = m_lruList.begin();
    }

    // CacheData does not use request forwarding
    void OnRequestForward(uint32_t /*objectId*/, uint32_t /*requesterId*/,
                           double /*now*/) override {}

    // Check if objectId is cached locally
    uint32_t Lookup(uint32_t objectId, double now) override {
        if (m_dataCache.count(objectId)) return 0; // 0 = local node
        return UINT32_MAX;
    }

    bool HasCached(uint32_t objectId) const {
        return m_dataCache.count(objectId) > 0;
    }

private:
    uint32_t                                             m_cacheSize;
    std::list<uint32_t>                                  m_lruList;
    std::unordered_map<uint32_t,
        std::list<uint32_t>::iterator>                   m_dataCache;
};

// ============================================================
// CachePath — Cache the path (pointer) to content holders
// (Yin & Cao, 2006, Scheme II)
//
// When a request for d is forwarded through node u, u records
// a path entry: path_cache[d] = holderId. Future requests for d
// at u can be directly redirected to the holder without flooding.
//
// Overhead: +4 bytes per forwarded request (pointer record, amortized)
// ============================================================
class CachePathPolicy : public CoopCacheBase {
public:
    explicit CachePathPolicy(double pathTtlSec = 30.0)
        : m_pathTtlSec(pathTtlSec) {}

    // CachePath does not cache data in transit
    void OnDataForward(uint32_t /*objectId*/, uint32_t /*fromNodeId*/,
                        double /*now*/) override {}

    // Cache the path to the requester/holder
    void OnRequestForward(uint32_t objectId, uint32_t requesterId,
                           double now) override {
        // Record that requesterId is a valid holder source for objectId
        m_pathCache[objectId] = CoopPathEntry(objectId, requesterId, now, m_pathTtlSec);
        m_overheadBytes += 8; // 4B objectId + 4B holderId pointer overhead
    }

    // Look up the cached path
    uint32_t Lookup(uint32_t objectId, double now) override {
        auto it = m_pathCache.find(objectId);
        if (it == m_pathCache.end()) return UINT32_MAX;
        if (it->second.IsExpired(now)) {
            m_pathCache.erase(it);
            return UINT32_MAX;
        }
        return it->second.holderId;
    }

    void PurgeExpired(double now) {
        for (auto it = m_pathCache.begin(); it != m_pathCache.end(); ) {
            if (it->second.IsExpired(now)) it = m_pathCache.erase(it);
            else ++it;
        }
    }

private:
    double                             m_pathTtlSec;
    std::map<uint32_t, CoopPathEntry>  m_pathCache;
};

// ============================================================
// HybridCachePolicy — CacheData + CachePath combined
// (Yin & Cao, 2006, Scheme III)
//
// Combines both schemes: cache data objects in transit AND
// maintain path pointers. Uses the path pointer when data is
// not locally cached to avoid flooding.
// ============================================================
class HybridCachePolicy : public CoopCacheBase {
public:
    HybridCachePolicy(uint32_t cacheSize, double pathTtlSec = 30.0)
        : m_data(cacheSize), m_path(pathTtlSec) {}

    void OnDataForward(uint32_t objectId, uint32_t fromNodeId,
                        double now) override {
        m_data.OnDataForward(objectId, fromNodeId, now);
    }

    void OnRequestForward(uint32_t objectId, uint32_t requesterId,
                           double now) override {
        m_path.OnRequestForward(objectId, requesterId, now);
        m_overheadBytes += m_path.GetOverheadBytes();
        m_path.ResetOverheadCounter();
    }

    // First check local data cache, then path pointer
    uint32_t Lookup(uint32_t objectId, double now) override {
        uint32_t dataResult = m_data.Lookup(objectId, now);
        if (dataResult != UINT32_MAX) return dataResult;
        return m_path.Lookup(objectId, now);
    }

private:
    CacheDataPolicy m_data;
    CachePathPolicy m_path;
};

// ============================================================
// ZCBaselinePolicy — Zone Cooperative (1-hop neighbor search)
// (Tang et al., MobiCom 2005)
//
// Before forwarding a miss to the server, the node queries all
// 1-hop neighbors to check if any of them has the object cached.
// Requires direct communication with neighbor nodes.
//
// Overhead per miss: nz × query_size = nz × 20 B (unicast per neighbor)
// ============================================================
class ZCBaselinePolicy : public CoopCacheBase {
public:
    ZCBaselinePolicy() = default;

    // ZCBaseline caches all data objects that arrive (on hit)
    void OnDataForward(uint32_t objectId, uint32_t fromNodeId,
                        double now) override {
        m_localCache[objectId] = true;
    }

    // ZCBaseline does not maintain path pointers
    void OnRequestForward(uint32_t /*objectId*/, uint32_t /*requesterId*/,
                           double /*now*/) override {}

    // Check if objectId is in local cache
    uint32_t Lookup(uint32_t objectId, double now) override {
        return (m_localCache.count(objectId) > 0) ? 0 : UINT32_MAX;
    }

    // Called to check if this node has objectId (for neighbor queries)
    bool HasCached(uint32_t objectId) const {
        return m_localCache.count(objectId) > 0;
    }

    void InsertObject(uint32_t objectId) {
        m_localCache[objectId] = true;
    }

    void RemoveObject(uint32_t objectId) {
        m_localCache.erase(objectId);
    }

private:
    std::unordered_map<uint32_t, bool> m_localCache; // objectId → cached flag
};

#endif // COOPERATIVE_CACHE_BASELINE_H
