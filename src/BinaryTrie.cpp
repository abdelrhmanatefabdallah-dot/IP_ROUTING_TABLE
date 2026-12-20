// BinaryTrie - part 1 (core): construction, insert, update, exact search and
// LONGEST PREFIX MATCH.
// Part 2 (delete with pruning, traversal, statistics, clear) is in
// BinaryTrieMaintenance.cpp. Both files implement the same class BinaryTrie.

#include "BinaryTrie.h"

BinaryTrie::BinaryTrie() : root_(std::make_unique<TrieNode>()), routeCount_(0), nodeCount_(1) {}

// ---------------------------------------------------------------------------
// INSERT  -  O(L), L = prefix length <= 32
// Walk the first L bits of the network address. Create any missing child on
// the way. The node reached after L steps represents the prefix: mark it as
// a route and store the routing information there.
// ---------------------------------------------------------------------------
bool BinaryTrie::insert(const RoutingEntry& entry) {
    const Prefix& prefix = entry.prefix();
    TrieNode* current = root_.get();

    for (int depth = 0; depth < prefix.length(); ++depth) {
        const int bit = prefix.network().bitAt(depth);
        if (current->children[bit] == nullptr) {
            current->children[bit] = std::make_unique<TrieNode>();
            ++nodeCount_;
        }
        current = current->children[bit].get();
    }

    if (current->isRoute) {
        return false;  // Duplicate prefix: keep the existing route untouched.
    }
    current->isRoute = true;
    current->route = entry;
    ++routeCount_;
    return true;
}

// ---------------------------------------------------------------------------
// UPDATE  -  O(L)
// Same walk as an exact search; only the data stored in the node changes.
// The trie shape never changes because the prefix stays the same.
// ---------------------------------------------------------------------------
bool BinaryTrie::update(const RoutingEntry& entry) {
    TrieNode* node = findNode(entry.prefix());
    if (node == nullptr || !node->isRoute) {
        return false;
    }
    node->route = entry;
    return true;
}

// ---------------------------------------------------------------------------
// EXACT SEARCH  -  O(L)
// ---------------------------------------------------------------------------
TrieNode* BinaryTrie::findNode(const Prefix& prefix) const {
    TrieNode* current = root_.get();
    for (int depth = 0; depth < prefix.length() && current != nullptr; ++depth) {
        current = current->children[prefix.network().bitAt(depth)].get();
    }
    return current;
}

const RoutingEntry* BinaryTrie::findExact(const Prefix& prefix) const {
    const TrieNode* node = findNode(prefix);
    if (node == nullptr || !node->isRoute) {
        return nullptr;
    }
    return &node->route;
}

// ---------------------------------------------------------------------------
// LONGEST PREFIX MATCH  -  O(W), W = 32 address bits
// Start at the root and follow the bits of the destination address. Every
// node on that path is a prefix of the address, so every route found on the
// path matches. Because we go deeper (longer prefixes) at each step, the
// LAST route seen is the longest match. Stop when the needed child is
// missing or after all 32 bits.
// ---------------------------------------------------------------------------
const RoutingEntry* BinaryTrie::longestPrefixMatch(const IPv4Address& address,
                                                   LookupTrace* trace) const {
    const RoutingEntry* bestMatch = nullptr;
    const TrieNode* current = root_.get();
    int depth = 0;

    while (true) {
        if (current->isRoute) {
            bestMatch = &current->route;  // A longer matching prefix replaces the previous best.
            if (trace != nullptr) {
                trace->matchesOnPath.push_back(current->route);
            }
        }
        if (depth == IPv4Address::kBitCount) {
            break;  // All 32 bits used: /32 host route level reached.
        }

        const TrieNode* next = current->children[address.bitAt(depth)].get();
        if (trace != nullptr) {
            ++trace->bitsExamined;
        }
        if (next == nullptr) {
            break;  // No longer prefix exists along this address.
        }
        current = next;
        ++depth;
    }

    if (trace != nullptr) {
        trace->deepestNodeReached = depth;
    }
    return bestMatch;
}

// ---------------------------------------------------------------------------
// COUNTERS  -  O(1): kept up to date by insert and remove
// ---------------------------------------------------------------------------
std::size_t BinaryTrie::routeCount() const {
    return routeCount_;
}

std::size_t BinaryTrie::nodeCount() const {
    return nodeCount_;
}

bool BinaryTrie::empty() const {
    return routeCount_ == 0;
}
