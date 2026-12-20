// BinaryTrie - part 2 (maintenance): delete with pruning, pre-order traversal
// for display, statistics and clear.
// Part 1 (construction, insert, update, exact search, longest prefix match)
// is in BinaryTrie.cpp. Both files implement the same class BinaryTrie.

#include "BinaryTrie.h"

// ---------------------------------------------------------------------------
// DELETE  -  O(L)
// Recursively walk down to the prefix node and clear its route flag. While
// the recursion returns back up, every child that became "useless" (no route
// and no children) is freed. Nodes still needed by another prefix always have
// a route or a child, so they are never removed. The root is never removed.
// ---------------------------------------------------------------------------
bool BinaryTrie::remove(const Prefix& prefix) {
    return removeRecursive(root_.get(), prefix, 0);
}

bool BinaryTrie::removeRecursive(TrieNode* node, const Prefix& prefix, int depth) {
    // Base case: this node represents the prefix itself.
    if (depth == prefix.length()) {
        if (!node->isRoute) {
            return false;  // Path exists, but only as part of a longer prefix.
        }
        node->isRoute = false;
        node->route = RoutingEntry();
        --routeCount_;
        return true;
    }

    const int bit = prefix.network().bitAt(depth);
    std::unique_ptr<TrieNode>& child = node->children[bit];
    if (child == nullptr) {
        return false;  // Path does not exist -> prefix was never inserted.
    }

    const bool removed = removeRecursive(child.get(), prefix, depth + 1);

    // Prune on the way back up: free the child if nothing needs it any more.
    if (removed && child->isUseless()) {
        child.reset();  // unique_ptr deletes the node
        --nodeCount_;
    }
    return removed;
}

// ---------------------------------------------------------------------------
// DISPLAY SUPPORT  -  O(N) where N = number of trie nodes
// ---------------------------------------------------------------------------
std::vector<RoutingEntry> BinaryTrie::getAllRoutes() const {
    std::vector<RoutingEntry> routes;
    routes.reserve(routeCount_);
    collectRoutes(root_.get(), routes);
    return routes;
}

void BinaryTrie::collectRoutes(const TrieNode* node, std::vector<RoutingEntry>& routes) const {
    if (node == nullptr) {
        return;
    }
    if (node->isRoute) {
        routes.push_back(node->route);  // Visit the node first (pre-order) ...
    }
    collectRoutes(node->children[0].get(), routes);  // ... then the 0 sub-trie ...
    collectRoutes(node->children[1].get(), routes);  // ... then the 1 sub-trie.
}

TrieStatistics BinaryTrie::computeStatistics() const {
    TrieStatistics stats;
    collectStatistics(root_.get(), 0, stats);
    stats.approximateMemoryBytes = stats.nodeCount * sizeof(TrieNode);
    return stats;
}

void BinaryTrie::collectStatistics(const TrieNode* node, int depth, TrieStatistics& stats) const {
    if (node == nullptr) {
        return;
    }
    ++stats.nodeCount;
    if (depth > stats.maxDepth) {
        stats.maxDepth = depth;
    }
    if (node->isRoute) {
        ++stats.routeCount;
        ++stats.routesPerLength[static_cast<std::size_t>(depth)];
    }
    if (!node->hasChildren()) {
        ++stats.leafCount;
        if (!node->isRoute && depth > 0) {
            ++stats.uselessNodeCount;  // Would indicate a pruning bug.
        }
    }
    collectStatistics(node->children[0].get(), depth + 1, stats);
    collectStatistics(node->children[1].get(), depth + 1, stats);
}

// ---------------------------------------------------------------------------
// CLEAR  -  O(T): the old tree is freed by unique_ptr
// ---------------------------------------------------------------------------
void BinaryTrie::clear() {
    root_ = std::make_unique<TrieNode>();  // The old tree is freed automatically.
    routeCount_ = 0;
    nodeCount_ = 1;
}
