#ifndef ROUTING_TABLE_H
#define ROUTING_TABLE_H

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

#include "BinaryTrie.h"
#include "RoutingEntry.h"

// Result of an operation that changes the table (insert / delete / update).
struct OperationResult {
    bool success = false;
    std::string message;
};

// Result of a longest-prefix-match lookup.
struct LookupResult {
    bool validInput = false;   // false -> the destination address was malformed
    bool found = false;        // false -> no route matches
    std::string message;       // human-readable summary
    IPv4Address destination;
    RoutingEntry route;        // the winning route (valid only when found)
    LookupTrace trace;         // how the trie walk went
};

// The router's routing table.
//
// This class is the layer between the user (text input) and the data
// structure: it validates every input string, converts it into IPv4Address /
// Prefix objects, calls the BinaryTrie, and turns the outcome into clear
// messages. ALL storage and searching is done by the BinaryTrie.
class RoutingTable {
public:
    static constexpr std::size_t kMaxInterfaceNameLength = 20;

    RoutingTable() = default;

    OperationResult addRoute(const std::string& cidr, const std::string& nextHop,
                             const std::string& interfaceName);
    OperationResult removeRoute(const std::string& cidr);
    OperationResult updateRoute(const std::string& cidr, const std::string& nextHop,
                                const std::string& interfaceName);

    LookupResult lookup(const std::string& destinationAddress) const;

    // Returns nullptr if 'cidr' is malformed or not in the table.
    const RoutingEntry* findRoute(const std::string& cidr) const;

    std::vector<RoutingEntry> getAllRoutes() const;
    TrieStatistics getStatistics() const;
    std::size_t size() const;       // number of routes, O(1)
    std::size_t nodeCount() const;  // number of trie nodes (incl. root), O(1)
    bool empty() const;
    void clear();

    // Formatted console output.
    void printRoutingTable(std::ostream& out) const;
    void printStatistics(std::ostream& out) const;

    // Prints a lookup result step by step: the address in binary, every
    // matching prefix met on the trie path, and the winning route.
    static void printLookupDetails(std::ostream& out, const LookupResult& result);

    // Fills the table with a realistic example (used by the demo and tests).
    void loadSampleRoutes();

    // Interface names: 1-20 characters, letters, digits and . / : _ -
    static bool isValidInterfaceName(const std::string& name, std::string& errorMessage);

private:
    // Validates the three text fields and builds a RoutingEntry.
    static bool buildEntry(const std::string& cidr, const std::string& nextHop,
                           const std::string& interfaceName, RoutingEntry& entry,
                           std::string& errorMessage);

    BinaryTrie trie_;
};

#endif  // ROUTING_TABLE_H
