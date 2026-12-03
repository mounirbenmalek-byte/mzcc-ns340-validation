#ifndef MZCC_ZCDI_CODEC_H
#define MZCC_ZCDI_CODEC_H
// Transport-neutral binary ZCDI extension, suitable for embedding in OLSR HELLO
// after explicit changes to ns-3.40 OLSR header serialization/parsing.
// Network byte order; fixed header 7 bytes; fixed entry 10 bytes.
// This does not change ns-3 OLSR by itself.
#include <cstddef>
#include <cstdint>
#include <vector>
namespace mzcc {
struct ZcdiEntryWire {
    std::uint32_t objectId;
    std::uint16_t holderId;       // 0xffff means unknown
    std::uint16_t distinctUsers;  // saturating count
    std::uint16_t score;          // quantized [0,1] to [0,65535]
};
struct ZcdiMessage {
    std::uint16_t senderId;
    std::uint16_t zoneId;
    std::uint8_t flags;
    std::vector<ZcdiEntryWire> entries;
};
class ZcdiCodec {
public:
    static constexpr std::uint8_t VERSION = 1;
    static constexpr std::size_t HEADER_BYTES = 7;
    static constexpr std::size_t ENTRY_BYTES = 10;
    static constexpr std::size_t MAX_ENTRIES = 50;
    static std::uint16_t Quantize(double score);
    static std::vector<std::uint8_t> Encode(const ZcdiMessage& msg);
    static bool Decode(const std::uint8_t* buffer, std::size_t length, ZcdiMessage& output);
};
}
#endif
