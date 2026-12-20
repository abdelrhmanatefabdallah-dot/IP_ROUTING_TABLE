#ifndef TRIE_NODE_H
#define TRIE_NODE_H

#include <memory>

#include "RoutingEntry.h"

// One node of the Binary Trie.
//
// The position of a node in the trie IS its prefix: the path of 0/1 edges
// from the root to the node spells the leading bits of a network address,
// and the depth of the node equals the prefix length.
//
//   children[0] -> sub-trie for the next bit = 0  (the "left" child)
//   children[1] -> sub-trie for the next bit = 1  (the "right" child)
//
// Most nodes are only "path" nodes. A node whose isRoute flag is true marks
// the end of a stored prefix and holds that prefix's routing information.
//
// std::unique_ptr owns the children, so when a node is destroyed its whole
// sub-trie is freed automatically (no manual delete, no memory leaks).
struct TrieNode {
    std::unique_ptr<TrieNode> children[2];
    bool isRoute = false;  // true -> a routing entry ends exactly at this node
    RoutingEntry route;    // meaningful only when isRoute is true

    bool hasChildren() const { return children[0] != nullptr || children[1] != nullptr; }

    // A node that stores no route and has no children serves no purpose;
    // deletion removes such nodes ("pruning").
    bool isUseless() const { return !isRoute && !hasChildren(); }
};

#endif  // TRIE_NODE_H
