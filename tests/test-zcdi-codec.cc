#include "../src/mzcc-zcdi-codec.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace mzcc;
int main() {
    ZcdiMessage m{12, 7, 3, {{0x01020304, 0xffff, 4, ZcdiCodec::Quantize(0.5)},
                              {0xffffffff, 15, 65535, 65535}}};
    const auto bytes = ZcdiCodec::Encode(m);
    assert(bytes.size() == 27);
    assert(bytes[0] == 1 && bytes[1] == 0 && bytes[2] == 12);
    assert(bytes[7] == 1 && bytes[8] == 2 && bytes[9] == 3 && bytes[10] == 4);
    ZcdiMessage decoded{};
    assert(ZcdiCodec::Decode(bytes.data(), bytes.size(), decoded));
    assert(decoded.senderId == 12 && decoded.zoneId == 7 && decoded.flags == 3);
    assert(decoded.entries.size() == 2 && decoded.entries[0].holderId == 65535);
    assert(decoded.entries[1].objectId == 0xffffffff && decoded.entries[1].score == 65535);
    assert(!ZcdiCodec::Decode(bytes.data(), bytes.size() - 1, decoded));
    auto extended = bytes; extended.push_back(0);
    assert(!ZcdiCodec::Decode(extended.data(), extended.size(), decoded));
    auto wrongCount = bytes; wrongCount[5] = 1;
    assert(!ZcdiCodec::Decode(wrongCount.data(), wrongCount.size(), decoded));
    ZcdiMessage sentinel{99, 88, 7, {{42, 43, 44, 45}}};
    auto unchanged = sentinel;
    assert(!ZcdiCodec::Decode(bytes.data(), bytes.size() - 1, sentinel));
    assert(sentinel.senderId == unchanged.senderId && sentinel.zoneId == unchanged.zoneId &&
           sentinel.flags == unchanged.flags && sentinel.entries.size() == unchanged.entries.size() &&
           sentinel.entries[0].objectId == unchanged.entries[0].objectId);
    auto corrupted = bytes; corrupted[0] = 2;
    assert(!ZcdiCodec::Decode(corrupted.data(), corrupted.size(), decoded));
    corrupted = bytes; corrupted[5] = 51;
    assert(!ZcdiCodec::Decode(corrupted.data(), corrupted.size(), decoded));
    assert(!ZcdiCodec::Decode(nullptr, 0, decoded));
    assert(ZcdiCodec::Quantize(-1) == 0 && ZcdiCodec::Quantize(2) == 65535);
    bool rejected = false;
    try { ZcdiCodec::Quantize(std::numeric_limits<double>::quiet_NaN()); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    ZcdiMessage tooMany{0, 0, 0, std::vector<ZcdiEntryWire>(51)};
    rejected = false;
    try { (void)ZcdiCodec::Encode(tooMany); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    std::cout << "PASS ZCDI codec tests\n";
}
