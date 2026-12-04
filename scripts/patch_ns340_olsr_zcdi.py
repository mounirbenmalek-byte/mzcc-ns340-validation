#!/usr/bin/env python3
"""Research-only ns-3.40 HELLO/ZCDI extension.

Patches a pristine ns-3.40 OLSR source tree. Private terminal HELLO
extension marker 0xff/0x5a; not interoperable with unpatched RFC 3626 OLSR.
Checks every anchor before writing any source.
"""
import argparse
from pathlib import Path

def once(text, old, new, name):
    found = text.count(old)
    if found != 1:
        raise RuntimeError(f"{name}: expected one exact anchor; got {found}: {old[:65]!r}")
    return text.replace(old, new)

def patch(root):
    base = root / "src/olsr/model"
    names = ("olsr-header.h", "olsr-header.cc",
             "olsr-routing-protocol.h", "olsr-routing-protocol.cc")
    files = {name: (base/name).read_text(encoding="utf-8") for name in names}
    h = files["olsr-header.h"]
    needle = "        std::vector<LinkMessage> linkMessages; //!< Link messages container."
    h = once(h, needle, needle + """
        // MZCC: research-only opaque native HELLO extension bytes.
        std::vector<uint8_t> mzccZcdi;
""", "olsr-header.h")
    files["olsr-header.h"] = h
    cc = files["olsr-header.cc"]
    cc = once(cc, "    return size;\n}\n\nvoid\nMessageHeader::Hello::Print",
"""    if (!mzccZcdi.empty())
    {
        NS_ASSERT(mzccZcdi.size() <= 507);
        size += 4 + mzccZcdi.size();
    }
    return size;
}

void
MessageHeader::Hello::Print""", "olsr-header.cc:size")
    cc = once(cc, """            i.WriteHtonU32(neigh_iter->Get());
        }
    }
}

uint32_t
MessageHeader::Hello::Deserialize""",
"""            i.WriteHtonU32(neigh_iter->Get());
        }
    }
    if (!mzccZcdi.empty())
    {
        i.WriteU8(0xff);
        i.WriteU8(0x5a);
        i.WriteHtonU16(static_cast<uint16_t>(4 + mzccZcdi.size()));
        for (auto byte : mzccZcdi) { i.WriteU8(byte); }
    }
}

uint32_t
MessageHeader::Hello::Deserialize""", "olsr-header.cc:serialize")
    cc = once(cc, """    this->linkMessages.clear();

    uint16_t helloSizeLeft = messageSize;""",
"""    this->linkMessages.clear();
    this->mzccZcdi.clear();

    uint16_t helloSizeLeft = messageSize;""", "olsr-header.cc:reset")
    cc = once(cc, """        lm.linkCode = i.ReadU8();
        i.ReadU8(); // Reserved
        uint16_t lmSize = i.ReadNtohU16();
        NS_ASSERT((lmSize - 4) % IPV4_ADDRESS_SIZE == 0);""",
"""        lm.linkCode = i.ReadU8();
        const uint8_t reserved = i.ReadU8();
        uint16_t lmSize = i.ReadNtohU16();
        NS_ASSERT(lmSize >= 4 && lmSize <= helloSizeLeft);
        if (lm.linkCode == 0xff && reserved == 0x5a)
        {
            NS_ASSERT(mzccZcdi.empty() && lmSize == helloSizeLeft);
            NS_ASSERT(lmSize <= 511);
            for (uint32_t j = 4; j < lmSize; ++j)
            {
                this->mzccZcdi.push_back(i.ReadU8());
            }
            helloSizeLeft -= lmSize;
            break;
        }
        NS_ASSERT((lmSize - 4) % IPV4_ADDRESS_SIZE == 0);""",
"olsr-header.cc:parse")
    files["olsr-header.cc"] = cc
    rh = once(rh, "#include <map>", "#include <deque>\n#include <map>", "olsr-routing-protocol.h:deque include");
    rh = once(rh, "#include <utility>", "#include <utility>", "olsr-routing-protocol.h:utility include");
    rh = files["olsr-routing-protocol.h"]
    needle = "    RoutingProtocol();\n    ~RoutingProtocol() override;"
    rh = once(rh, needle, needle + """
    struct MzccZcdiReception
    {
        Ipv4Address originator;
        std::vector<uint8_t> payload;
        Time receivedAt;
        uint16_t messageSequence;
    };
    std::vector<MzccZcdiReception> TakeMzccZcdiReceived();
    uint64_t GetMzccZcdiQueueDrops() const;
    void SetMzccZcdiHelloPayload(const std::vector<uint8_t>& payload);
    const std::map<Ipv4Address, std::vector<uint8_t>>& GetMzccZcdiReceived() const;
    const std::map<Ipv4Address, Time>& GetMzccZcdiReceivedAt() const;
""", "olsr-routing-protocol.h:API")
    needle = "    Ipv4Address m_mainAddress; //!< the node main address."
    rh = once(rh, needle, needle + """
    std::vector<uint8_t> m_mzccZcdiHelloPayload;
    std::map<Ipv4Address, std::vector<uint8_t>> m_mzccZcdiReceived;
    std::map<Ipv4Address, Time> m_mzccZcdiReceivedAt;
    std::deque<MzccZcdiReception> m_mzccZcdiReceptionQueue;
    uint64_t m_mzccZcdiQueueDrops{0};
""", "olsr-routing-protocol.h:state")
    files["olsr-routing-protocol.h"] = rh
    rc = files["olsr-routing-protocol.cc"]
    rc = once(rc, """    const olsr::MessageHeader::Hello& hello = msg.GetHello();

    LinkSensing""",
"""    const olsr::MessageHeader::Hello& hello = msg.GetHello();
    if (!hello.mzccZcdi.empty())
    {
        const Time receivedAt = Simulator::Now();
        const Ipv4Address originator = msg.GetOriginatorAddress();
        m_mzccZcdiReceived[originator] = hello.mzccZcdi;
        m_mzccZcdiReceivedAt[originator] = receivedAt;
        constexpr std::size_t MAX_MZCC_ZCDI_RECEPTIONS = 256;
        if (m_mzccZcdiReceptionQueue.size() >= MAX_MZCC_ZCDI_RECEPTIONS)
        {
            m_mzccZcdiReceptionQueue.pop_front();
            ++m_mzccZcdiQueueDrops;
        }
        m_mzccZcdiReceptionQueue.push_back(
            {originator, hello.mzccZcdi, receivedAt,
             msg.GetMessageSequenceNumber()});
    }

    LinkSensing""", "olsr-routing-protocol.cc:receive")
    needle = "    hello.SetHTime(m_helloInterval);\n    hello.willingness = m_willingness;"
    rc = once(rc, needle, needle + """
    hello.mzccZcdi = m_mzccZcdiHelloPayload;""", "olsr-routing-protocol.cc:send")
    needle = "void\nRoutingProtocol::SendHello()"
    rc = once(rc, needle, """void
RoutingProtocol::SetMzccZcdiHelloPayload(const std::vector<uint8_t>& payload)
{
    NS_ABORT_MSG_IF(payload.size() > 507, "MZCC HELLO ZCDI payload too large");
    m_mzccZcdiHelloPayload = payload;
}

const std::map<Ipv4Address, std::vector<uint8_t>>&
RoutingProtocol::GetMzccZcdiReceived() const
{
    return m_mzccZcdiReceived;
}

const std::map<Ipv4Address, Time>&
RoutingProtocol::GetMzccZcdiReceivedAt() const
{
    return m_mzccZcdiReceivedAt;
}

std::vector<RoutingProtocol::MzccZcdiReception>
RoutingProtocol::TakeMzccZcdiReceived()
{
    std::vector<MzccZcdiReception> result;
    result.reserve(m_mzccZcdiReceptionQueue.size());
    while (!m_mzccZcdiReceptionQueue.empty())
    {
        result.push_back(std::move(m_mzccZcdiReceptionQueue.front()));
        m_mzccZcdiReceptionQueue.pop_front();
    }
    return result;
}

uint64_t
RoutingProtocol::GetMzccZcdiQueueDrops() const
{
    return m_mzccZcdiQueueDrops;
}

""" + needle, "olsr-routing-protocol.cc:accessors")
    files["olsr-routing-protocol.cc"] = rc
    for name, content in files.items():
        (base/name).write_text(content, encoding="utf-8")
    print("PASS patched ns-3.40 native OLSR HELLO for private ZCDI extension")

if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("ns3_root", type=Path)
    args = cli.parse_args()
    patch(args.ns3_root)
