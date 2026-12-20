#include "RoutingTable.h"

#include <cctype>
#include <iomanip>
#include <sstream>

#include "StringUtils.h"

namespace {

// Prints a horizontal line made of '-' characters.
void printSeparator(std::ostream& out, int width) {
    out << std::string(static_cast<std::size_t>(width), '-') << '\n';
}

}  // namespace

// ---------------------------------------------------------------------------
// Validation helpers
// ---------------------------------------------------------------------------
bool RoutingTable::isValidInterfaceName(const std::string& name, std::string& errorMessage) {
    if (name.empty()) {
        errorMessage = "Interface name is empty.";
        return false;
    }
    if (name.size() > kMaxInterfaceNameLength) {
        errorMessage = "Interface name is too long (maximum " +
                       std::to_string(kMaxInterfaceNameLength) + " characters).";
        return false;
    }
    for (char c : name) {
        const bool allowed = std::isalnum(static_cast<unsigned char>(c)) || c == '.' ||
                             c == '/' || c == ':' || c == '_' || c == '-';
        if (!allowed) {
            errorMessage = "Interface name '" + name +
                           "' contains an invalid character. Use letters, digits and . / : _ -";
            return false;
        }
    }
    return true;
}

bool RoutingTable::buildEntry(const std::string& cidr, const std::string& nextHop,
                              const std::string& interfaceName, RoutingEntry& entry,
                              std::string& errorMessage) {
    Prefix prefix;
    if (!Prefix::tryParse(cidr, prefix, errorMessage)) {
        return false;
    }

    IPv4Address nextHopAddress;
    std::string nextHopError;
    if (!IPv4Address::tryParse(nextHop, nextHopAddress, nextHopError)) {
        errorMessage = "Invalid next hop: " + nextHopError;
        return false;
    }

    const std::string cleanInterface = StringUtils::trim(interfaceName);
    if (!isValidInterfaceName(cleanInterface, errorMessage)) {
        return false;
    }

    entry = RoutingEntry(prefix, nextHopAddress, cleanInterface);
    return true;
}

// ---------------------------------------------------------------------------
// Operations
// ---------------------------------------------------------------------------
OperationResult RoutingTable::addRoute(const std::string& cidr, const std::string& nextHop,
                                       const std::string& interfaceName) {
    OperationResult result;
    RoutingEntry entry;
    if (!buildEntry(cidr, nextHop, interfaceName, entry, result.message)) {
        return result;
    }

    if (!trie_.insert(entry)) {
        const RoutingEntry* existing = trie_.findExact(entry.prefix());
        result.message = "Route " + entry.prefix().toString() + " already exists (" +
                         existing->toString() + "). Use 'Update' to change it.";
        return result;
    }

    result.success = true;
    result.message = "Route added: " + entry.toString();
    return result;
}

OperationResult RoutingTable::removeRoute(const std::string& cidr) {
    OperationResult result;
    Prefix prefix;
    if (!Prefix::tryParse(cidr, prefix, result.message)) {
        return result;
    }
    if (trie_.empty()) {
        result.message = "The routing table is empty. There is nothing to delete.";
        return result;
    }
    if (!trie_.remove(prefix)) {
        result.message = "Route " + prefix.toString() + " was not found in the routing table.";
        return result;
    }
    result.success = true;
    result.message = "Route " + prefix.toString() + " deleted.";
    return result;
}

OperationResult RoutingTable::updateRoute(const std::string& cidr, const std::string& nextHop,
                                          const std::string& interfaceName) {
    OperationResult result;
    RoutingEntry entry;
    if (!buildEntry(cidr, nextHop, interfaceName, entry, result.message)) {
        return result;
    }

    const RoutingEntry* existing = trie_.findExact(entry.prefix());
    if (existing == nullptr) {
        result.message = "Route " + entry.prefix().toString() +
                         " was not found. Use 'Insert' to add a new route.";
        return result;
    }

    const std::string oldDescription = existing->toString();
    trie_.update(entry);  // Cannot fail: the prefix exists (checked above).
    result.success = true;
    result.message = "Route updated.\n  Old: " + oldDescription + "\n  New: " + entry.toString();
    return result;
}

LookupResult RoutingTable::lookup(const std::string& destinationAddress) const {
    LookupResult result;
    std::string error;
    if (!IPv4Address::tryParse(destinationAddress, result.destination, error)) {
        result.message = "Invalid destination: " + error;
        return result;
    }
    result.validInput = true;

    const RoutingEntry* match = trie_.longestPrefixMatch(result.destination, &result.trace);
    if (match == nullptr) {
        result.message = "No matching route found.";
        return result;
    }

    result.found = true;
    result.route = *match;
    result.message = "Longest prefix match: " + match->toString();
    return result;
}

const RoutingEntry* RoutingTable::findRoute(const std::string& cidr) const {
    Prefix prefix;
    std::string error;
    if (!Prefix::tryParse(cidr, prefix, error)) {
        return nullptr;
    }
    return trie_.findExact(prefix);
}

std::vector<RoutingEntry> RoutingTable::getAllRoutes() const {
    return trie_.getAllRoutes();
}

TrieStatistics RoutingTable::getStatistics() const {
    return trie_.computeStatistics();
}

std::size_t RoutingTable::size() const {
    return trie_.routeCount();
}

std::size_t RoutingTable::nodeCount() const {
    return trie_.nodeCount();
}

bool RoutingTable::empty() const {
    return trie_.empty();
}

void RoutingTable::clear() {
    trie_.clear();
}

// ---------------------------------------------------------------------------
// Display
// ---------------------------------------------------------------------------
void RoutingTable::printRoutingTable(std::ostream& out) const {
    const std::vector<RoutingEntry> routes = trie_.getAllRoutes();
    if (routes.empty()) {
        out << "The routing table is empty.\n";
        return;
    }

    const int tableWidth = 104;
    printSeparator(out, tableWidth);
    out << std::left << std::setw(4) << "No." << std::setw(20) << "Destination (CIDR)"
        << std::setw(17) << "Subnet Mask" << std::setw(5) << "Len" << std::setw(17)
        << "Next Hop" << std::setw(13) << "Interface"
        << "Address Range" << '\n';
    printSeparator(out, tableWidth);

    int rowNumber = 1;
    for (const RoutingEntry& route : routes) {
        const Prefix& prefix = route.prefix();
        const std::string range =
            prefix.firstAddress().toString() + " - " + prefix.lastAddress().toString();
        out << std::left << std::setw(4) << rowNumber++ << std::setw(20) << prefix.toString()
            << std::setw(17) << prefix.subnetMask().toString() << std::setw(5)
            << ("/" + std::to_string(prefix.length())) << std::setw(17) << route.nextHopText()
            << std::setw(13) << route.interfaceName() << range << '\n';
    }
    printSeparator(out, tableWidth);
    out << "Total routes: " << routes.size()
        << "   (listed in trie pre-order = sorted by network address, shorter prefix first)\n";
}

void RoutingTable::printStatistics(std::ostream& out) const {
    const TrieStatistics stats = trie_.computeStatistics();

    out << "Binary Trie statistics\n";
    printSeparator(out, 50);
    out << std::left << std::setw(36) << "Routing entries (prefixes stored)" << stats.routeCount << '\n'
        << std::setw(36) << "Trie nodes (including root)" << stats.nodeCount << '\n'
        << std::setw(36) << "Path-only nodes (no route)" << (stats.nodeCount - stats.routeCount) << '\n'
        << std::setw(36) << "Leaf nodes" << stats.leafCount << '\n'
        << std::setw(36) << "Maximum depth (longest prefix)" << stats.maxDepth << '\n'
        << std::setw(36) << "Maximum possible depth (IPv4)" << IPv4Address::kBitCount << '\n'
        << std::setw(36) << "Size of one TrieNode" << sizeof(TrieNode) << " bytes\n"
        << std::setw(36) << "Approximate trie memory" << stats.approximateMemoryBytes << " bytes\n";
    if (stats.routeCount > 0) {
        std::ostringstream ratio;
        ratio << std::fixed << std::setprecision(2)
              << static_cast<double>(stats.nodeCount) / static_cast<double>(stats.routeCount);
        out << std::setw(36) << "Nodes per route" << ratio.str() << '\n';
    }
    out << std::setw(36) << "Empty leaves (pruning check)" << stats.uselessNodeCount
        << (stats.uselessNodeCount == 0 ? "  (OK)" : "  (ERROR)") << '\n';

    if (stats.routeCount > 0) {
        out << "\nRoutes per prefix length:\n";
        for (std::size_t length = 0; length < stats.routesPerLength.size(); ++length) {
            if (stats.routesPerLength[length] > 0) {
                out << "  /" << std::left << std::setw(4) << length << stats.routesPerLength[length]
                    << '\n';
            }
        }
    }
}

void RoutingTable::printLookupDetails(std::ostream& out, const LookupResult& result) {
    if (!result.validInput) {
        out << result.message << '\n';
        return;
    }

    out << "Destination      : " << result.destination.toString() << '\n'
        << "In binary        : " << result.destination.toBinaryString() << '\n'
        << "Trie walk        : " << result.trace.bitsExamined << " of " << IPv4Address::kBitCount
        << " bits examined, walk ended at depth " << result.trace.deepestNodeReached
        << (result.trace.deepestNodeReached == IPv4Address::kBitCount
                ? " (all 32 bits used)\n"
                : " (no child for the next bit)\n");

    if (!result.found) {
        out << "Matching prefixes: none\n"
            << "Result           : No matching route found. The packet would be dropped.\n";
        return;
    }

    out << "Matching prefixes on the path (shortest -> longest):\n";
    const std::size_t lastIndex = result.trace.matchesOnPath.size() - 1;
    for (std::size_t i = 0; i < result.trace.matchesOnPath.size(); ++i) {
        const RoutingEntry& candidate = result.trace.matchesOnPath[i];
        out << (i == lastIndex ? "  >> " : "     ") << std::left << std::setw(20)
            << candidate.prefix().toString() << std::setw(25)
            << ("next hop " + candidate.nextHopText()) << candidate.interfaceName()
            << (i == lastIndex ? "   <== LONGEST MATCH" : "") << '\n';
    }

    const RoutingEntry& best = result.route;
    out << "Prefix bits      : " << best.prefix().toBitString() << '\n';
    if (best.isDirectlyConnected()) {
        out << "Result           : Deliver directly on interface " << best.interfaceName()
            << " (network " << best.prefix().toString() << " is directly connected).\n";
    } else {
        out << "Result           : Forward to next hop " << best.nextHop().toString()
            << " via interface " << best.interfaceName() << " (matched "
            << best.prefix().toString() << ").\n";
    }
}

// ---------------------------------------------------------------------------
// Example data: a small enterprise edge router.
// ---------------------------------------------------------------------------
void RoutingTable::loadSampleRoutes() {
    struct SampleRoute {
        const char* cidr;
        const char* nextHop;
        const char* interfaceName;
    };
    const SampleRoute samples[] = {
        {"0.0.0.0/0", "203.0.113.1", "eth0"},        // default route to the ISP
        {"203.0.113.0/30", "0.0.0.0", "eth0"},       // link to the ISP (directly connected)
        {"10.0.0.0/8", "10.255.0.1", "eth1"},        // whole corporate network
        {"10.1.0.0/16", "10.255.1.1", "eth2"},       // Cairo campus
        {"10.1.2.0/24", "10.255.2.1", "eth3"},       // Cairo campus, engineering floor
        {"10.1.2.200/32", "10.255.3.1", "eth4"},     // a single server (host route)
        {"172.16.0.0/12", "172.31.255.1", "eth5"},   // partner network
        {"192.168.0.0/16", "192.168.255.1", "eth6"}, // branch offices
        {"192.168.1.0/24", "0.0.0.0", "eth7"},       // local LAN (directly connected)
    };
    for (const SampleRoute& sample : samples) {
        addRoute(sample.cidr, sample.nextHop, sample.interfaceName);  // duplicates are ignored
    }
}
