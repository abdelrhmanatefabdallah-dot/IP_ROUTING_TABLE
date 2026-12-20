#include "RoutingEntry.h"

RoutingEntry::RoutingEntry() : prefix_(), nextHop_(), interfaceName_() {}

RoutingEntry::RoutingEntry(const Prefix& prefix, const IPv4Address& nextHop,
                           const std::string& interfaceName)
    : prefix_(prefix), nextHop_(nextHop), interfaceName_(interfaceName) {}

const Prefix& RoutingEntry::prefix() const {
    return prefix_;
}

const IPv4Address& RoutingEntry::nextHop() const {
    return nextHop_;
}

const std::string& RoutingEntry::interfaceName() const {
    return interfaceName_;
}

bool RoutingEntry::isDirectlyConnected() const {
    return nextHop_.toUInt() == 0;
}

std::string RoutingEntry::nextHopText() const {
    return isDirectlyConnected() ? "direct" : nextHop_.toString();
}

std::string RoutingEntry::toString() const {
    if (isDirectlyConnected()) {
        return prefix_.toString() + " directly connected on " + interfaceName_;
    }
    return prefix_.toString() + " via " + nextHop_.toString() + " on " + interfaceName_;
}

bool RoutingEntry::operator==(const RoutingEntry& other) const {
    return prefix_ == other.prefix_ && nextHop_ == other.nextHop_ &&
           interfaceName_ == other.interfaceName_;
}
