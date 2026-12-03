// ns-3.40 smoke test for the research HELLO/ZCDI serialization patch.
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/olsr-header.h"
#include <cstdint>
#include <iostream>
#include <vector>
using namespace ns3;
int main()
{
    const std::vector<uint8_t> data = {
        1, 0, 7, 0, 2, 1, 0, 0, 1, 0xe2, 0x40, 0, 7, 0, 3, 0xbf, 0xff
    };
    olsr::MessageHeader sent;
    sent.SetVTime(Seconds(6));
    sent.SetOriginatorAddress(Ipv4Address("10.0.0.1"));
    sent.SetTimeToLive(1);
    sent.SetHopCount(0);
    sent.SetMessageSequenceNumber(100);
    auto& hello = sent.GetHello();
    hello.SetHTime(Seconds(2));
    hello.willingness = olsr::Willingness::DEFAULT;
    olsr::MessageHeader::Hello::LinkMessage link;
    link.linkCode = 6;
    link.neighborInterfaceAddresses.push_back(Ipv4Address("10.0.0.2"));
    hello.linkMessages.push_back(link);
    hello.mzccZcdi = data;
    Ptr<Packet> packet = Create<Packet>();
    packet->AddHeader(sent);
    NS_ABORT_MSG_IF(packet->GetSize() != sent.GetSerializedSize(), "serialized HELLO size mismatch");
    olsr::MessageHeader received;
    const auto removed = packet->RemoveHeader(received);
    NS_ABORT_MSG_IF(removed != sent.GetSerializedSize() || packet->GetSize() != 0,
                    "HELLO bytes not consumed exactly");
    const auto& parsed = received.GetHello();
    NS_ABORT_MSG_IF(parsed.linkMessages.size() != 1 ||
                    parsed.linkMessages[0].neighborInterfaceAddresses.size() != 1 ||
                    parsed.linkMessages[0].neighborInterfaceAddresses[0] != Ipv4Address("10.0.0.2"),
                    "neighbor field corrupt");
    NS_ABORT_MSG_IF(parsed.mzccZcdi != data, "ZCDI payload corrupt");
    std::cout << "PASS native HELLO/ZCDI serialization, payload bytes " << data.size() << "\n";
    return 0;
}
