#ifndef ROUTING_ENTRY_H
#define ROUTING_ENTRY_H

#include <string>

#include "IPv4Address.h"
#include "Prefix.h"

// One row of the routing table:
//   destination prefix  ->  next-hop router address + outgoing interface
//
// A next hop of 0.0.0.0 means "directly connected": the destination network
// is attached to the interface itself, so no gateway router is needed.
class RoutingEntry {
public:
    RoutingEntry();
    RoutingEntry(const Prefix& prefix, const IPv4Address& nextHop, const std::string& interfaceName);

    const Prefix& prefix() const;
    const IPv4Address& nextHop() const;
    const std::string& interfaceName() const;

    bool isDirectlyConnected() const;

    // "10.0.0.3" or "direct" for a next hop of 0.0.0.0.
    std::string nextHopText() const;

    // "10.1.2.0/24 via 10.0.0.3 on eth2"
    std::string toString() const;

    bool operator==(const RoutingEntry& other) const;

private:
    Prefix prefix_;
    IPv4Address nextHop_;
    std::string interfaceName_;
};

#endif  // ROUTING_ENTRY_H
