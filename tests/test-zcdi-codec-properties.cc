#include "../src/mzcc-zcdi-codec.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>
int main() {
    std::mt19937 gen(340);
    std::uniform_int_distribution<uint32_t> any32(0, 0xffffffffu);
    for (std::size_t count = 0; count <= mzcc::ZcdiCodec::MAX_ENTRIES; ++count) {
        mzcc::ZcdiMessage src{};
        src.senderId = static_cast<uint16_t>(any32(gen));
        src.zoneId = static_cast<uint16_t>(any32(gen));
        src.flags = static_cast<uint8_t>(any32(gen));
        for (std::size_t i = 0; i < count; ++i)
            src.entries.push_back({any32(gen), static_cast<uint16_t>(any32(gen)),
                                   static_cast<uint16_t>(any32(gen)), static_cast<uint16_t>(any32(gen))});
        const auto wire = mzcc::ZcdiCodec::Encode(src);
        assert(wire.size() == 7 + count * 10);
        mzcc::ZcdiMessage dst{};
        assert(mzcc::ZcdiCodec::Decode(wire.data(), wire.size(), dst));
        assert(dst.senderId == src.senderId && dst.zoneId == src.zoneId &&
               dst.flags == src.flags && dst.entries.size() == count);
        for (std::size_t i = 0; i < count; ++i) {
            assert(dst.entries[i].objectId == src.entries[i].objectId);
            assert(dst.entries[i].holderId == src.entries[i].holderId);
            assert(dst.entries[i].distinctUsers == src.entries[i].distinctUsers);
            assert(dst.entries[i].score == src.entries[i].score);
        }
        assert(!mzcc::ZcdiCodec::Decode(wire.data(), wire.size() - 1, dst));
        for (std::size_t n = 0; n < wire.size(); ++n) {
            mzcc::ZcdiMessage sentinel{7, 8, 9, {{10, 11, 12, 13}}};
            assert(!mzcc::ZcdiCodec::Decode(wire.data(), n, sentinel));
            assert(sentinel.senderId == 7 && sentinel.zoneId == 8 &&
                   sentinel.flags == 9 && sentinel.entries.size() == 1 &&
                   sentinel.entries[0].objectId == 10);
        }
        auto trailing = wire; trailing.push_back(0);
        assert(!mzcc::ZcdiCodec::Decode(trailing.data(), trailing.size(), dst));
        auto badVersion = wire;
        badVersion[0] = static_cast<uint8_t>(mzcc::ZcdiCodec::VERSION + 1);
        assert(!mzcc::ZcdiCodec::Decode(badVersion.data(), badVersion.size(), dst));
    }
    std::cout << "PASS 51 deterministic ZCDI roundtrips and truncation checks\n";
}
