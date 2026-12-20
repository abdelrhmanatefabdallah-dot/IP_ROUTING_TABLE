#ifndef BINARY_TRIE_H
#define BINARY_TRIE_H

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

#include "IPv4Address.h"
#include "Prefix.h"
#include "RoutingEntry.h"
#include "TrieNode.h"

// Extra information collected during a longest-prefix-match lookup.
// Used by the menu to show HOW the answer was found (useful for the demo).
struct LookupTrace {
    std::vector<RoutingEntry> matchesOnPath;  // every stored prefix passed, shortest first
    int bitsExamined = 0;                     // address bits read during the walk (<= 32)
    int deepestNodeReached = 0;               // depth where the walk stopped
};

// Statistics gathered by one full traversal of the trie.
struct TrieStatistics {
    std::size_t routeCount = 0;           // nodes with isRoute == true
    std::size_t nodeCount = 0;            // all nodes, including the root
    std::size_t leafCount = 0;            // nodes with no children
    std::size_t uselessNodeCount = 0;     // leaves (other than the root) without a route; always 0
    int maxDepth = 0;                     // depth of the deepest node (root = 0)
    std::size_t approximateMemoryBytes = 0;
    std::array<std::size_t, Prefix::kMaxLength + 1> routesPerLength{};  // index = prefix length
};

// Binary Trie (also called a radix-2 trie or 1-bit trie) keyed by IPv4 prefixes.
//
// Every edge represents one bit of an address: children[0] for bit 0 and
// children[1] for bit 1. A prefix of length L is stored at depth L, so every
// operation walks at most 32 edges, no matter how many routes are stored.
class BinaryTrie {
public:
    BinaryTrie();

    // The trie owns its nodes through unique_ptr. Copying a whole trie is not
    // needed by this program, so it is disabled to prevent accidental copies.
    // The default destructor frees every node (each unique_ptr frees its child).
    BinaryTrie(const BinaryTrie&) = delete;
    BinaryTrie& operator=(const BinaryTrie&) = delete;

    // Adds a route. Returns false (and changes nothing) if the same prefix
    // is already stored; the caller should use update() instead.
    bool insert(const RoutingEntry& entry);

    // Replaces the next hop / interface of an existing prefix.
    // Returns false if the prefix is not stored.
    bool update(const RoutingEntry& entry);

    // Removes the route for exactly this prefix and frees every node that is
    // no longer needed. Returns false if the prefix is not stored.
    bool remove(const Prefix& prefix);

    // Exact-match search: returns the entry stored for this exact prefix,
    // or nullptr. The pointer is valid until the trie is next modified.
    const RoutingEntry* findExact(const Prefix& prefix) const;

    // LONGEST PREFIX MATCH: walks the address bit by bit from the root and
    // remembers the last node that stored a route. Returns nullptr when no
    // prefix (not even 0.0.0.0/0) matches. If 'trace' is not null it is
    // filled with the details of the walk.
    const RoutingEntry* longestPrefixMatch(const IPv4Address& address,
                                           LookupTrace* trace = nullptr) const;

    // All routes in pre-order (bit 0 before bit 1). This yields the routes
    // sorted by network address, and a shorter prefix before the longer
    // prefixes nested inside it.
    std::vector<RoutingEntry> getAllRoutes() const;

    // Walks the whole trie and returns structural statistics.
    TrieStatistics computeStatistics() const;

    std::size_t routeCount() const;  // O(1)
    std::size_t nodeCount() const;   // O(1), includes the root
    bool empty() const;              // true when no routes are stored
    void clear();                    // removes every route

private:
    // Follows the bits of 'prefix'. Returns the node at depth prefix.length()
    // or nullptr if the path does not exist.
    TrieNode* findNode(const Prefix& prefix) const;

    bool removeRecursive(TrieNode* node, const Prefix& prefix, int depth);
    void collectRoutes(const TrieNode* node, std::vector<RoutingEntry>& routes) const;
    void collectStatistics(const TrieNode* node, int depth, TrieStatistics& stats) const;

    std::unique_ptr<TrieNode> root_;  // depth 0; represents the empty prefix (/0)
    std::size_t routeCount_;
    std::size_t nodeCount_;
};

#endif  // BINARY_TRIE_H
