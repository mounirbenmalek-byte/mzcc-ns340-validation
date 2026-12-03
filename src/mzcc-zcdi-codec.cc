#include "mzcc-zcdi-codec.h"
#include <cmath>
#include <stdexcept>
#include <utility>
namespace mzcc {
namespace {
void Put16(std::vector<std::uint8_t>& b, std::uint16_t n) {
    b.push_back(static_cast<std::uint8_t>(n >> 8));
    b.push_back(static_cast<std::uint8_t>(n));
}
void Put32(std::vector<std::uint8_t>& b, std::uint32_t n) {
    b.push_back(static_cast<std::uint8_t>(n >> 24));
    b.push_back(static_cast<std::uint8_t>(n >> 16));
    b.push_back(static_cast<std::uint8_t>(n >> 8));
    b.push_back(static_cast<std::uint8_t>(n));
}
std::uint16_t Read16(const std::uint8_t* b) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[0]) << 8) | b[1]);
}
std::uint32_t Read32(const std::uint8_t* b) {
    return (static_cast<std::uint32_t>(b[0]) << 24) |
           (static_cast<std::uint32_t>(b[1]) << 16) |
           (static_cast<std::uint32_t>(b[2]) << 8) | b[3];
}
}
std::uint16_t ZcdiCodec::Quantize(double score) {
    if (!std::isfinite(score)) throw std::invalid_argument("ZCDI score is not finite");
    if (score <= 0.0) return 0;
    if (score >= 1.0) return 65535;
    return static_cast<std::uint16_t>(std::lround(score * 65535.0));
}
std::vector<std::uint8_t> ZcdiCodec::Encode(const ZcdiMessage& msg) {
    if (msg.entries.size() > MAX_ENTRIES)
        throw std::invalid_argument("ZCDI exceeds supported Top-K entries");
    std::vector<std::uint8_t> wire;
    wire.reserve(HEADER_BYTES + ENTRY_BYTES * msg.entries.size());
    wire.push_back(VERSION);
    Put16(wire, msg.senderId);
    Put16(wire, msg.zoneId);
    wire.push_back(static_cast<std::uint8_t>(msg.entries.size()));
    wire.push_back(msg.flags);
    for (const auto& entry : msg.entries) {
        Put32(wire, entry.objectId);
        Put16(wire, entry.holderId);
        Put16(wire, entry.distinctUsers);
        Put16(wire, entry.score);
    }
    return wire;
}
bool ZcdiCodec::Decode(const std::uint8_t* b, std::size_t length, ZcdiMessage& output) {
    if (!b || length < HEADER_BYTES || b[0] != VERSION) return false;
    const auto count = b[5];
    if (count > MAX_ENTRIES || length != HEADER_BYTES + ENTRY_BYTES * count) return false;
    ZcdiMessage tmp;
    tmp.senderId = Read16(b + 1);
    tmp.zoneId = Read16(b + 3);
    tmp.flags = b[6];
    tmp.entries.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto* p = b + HEADER_BYTES + ENTRY_BYTES * i;
        tmp.entries.push_back({Read32(p), Read16(p + 4), Read16(p + 6), Read16(p + 8)});
    }
    output = std::move(tmp);
    return true;
}
}
