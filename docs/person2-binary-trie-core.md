# Binary Trie Core – Insert, Update, Exact Search and Longest Prefix Match

**Project 24 – IP Routing Table (Longest Prefix Match) using a Binary Trie**
SWE210 Data Structures and Algorithms – Fall 2026

**My part (Person 2 of 4):** the trie data structure itself and the main algorithm of the project,
**Longest Prefix Match (LPM)**.

## Files

| File | Contents |
|---|---|
| `include/TrieNode.h` | The trie node: `children[2]` (bit 0 / bit 1), `isRoute` flag, `route` data |
| `include/BinaryTrie.h` | The `BinaryTrie` class declaration (whole public interface) and the `LookupTrace` / `TrieStatistics` structs |
| `src/BinaryTrie.cpp` | Constructor, `insert`, `update`, `findNode`, `findExact`, `longestPrefixMatch`, O(1) counters |

The rest of the class (delete with pruning, traversal, statistics, `clear`) is in
`BinaryTrieMaintenance.cpp`, which belongs to Person 3.

## Idea

Every bit of an IPv4 address is a branch in a binary tree: `children[0]` for bit 0 and `children[1]`
for bit 1. The node reached by following the first L bits of a network address represents the prefix
of length L. The root (depth 0) is the default route `0.0.0.0/0`. Overlapping prefixes such as
`10.0.0.0/8`, `10.1.0.0/16` and `10.1.2.0/24` lie on the **same path**, and the shorter prefix is an ancestor of the longer ones.

## Node

```cpp
struct TrieNode {
    std::unique_ptr<TrieNode> children[2]; // [0] = next bit 0 (left), [1] = next bit 1 (right)
    bool isRoute = false;                  // a stored prefix ends exactly here
    RoutingEntry route;                    // its next hop and interface (valid if isRoute)
};
```

`std::unique_ptr` makes every parent the owner of its children, so the whole tree is freed
automatically and there are no memory leaks.

## Algorithms

**Insert – O(L), L ≤ 32**
```
node ← root
for depth ← 0 to L−1:
    bit ← network.bitAt(depth)
    if node.children[bit] = NULL: node.children[bit] ← new node
    node ← node.children[bit]
if node.isRoute: return FALSE            // duplicate prefix
node.isRoute ← TRUE; node.route ← entry; return TRUE
```

**Update – O(L):** follow the L bits without creating nodes. If the node exists and is a route,
replace its next hop and interface. The shape of the trie does not change.

**Longest Prefix Match – O(32)**
```
best ← NULL; node ← root; depth ← 0
loop:
    if node.isRoute: best ← node.route    // deeper = longer prefix
    if depth = 32: break
    next ← node.children[address.bitAt(depth)]
    if next = NULL: break
    node ← next; depth ← depth + 1
return best                               // NULL → "No matching route found."
```
Every node on the walk is a prefix of the address, so every route met matches. The depth grows by
one each step, so the **last** route met is the **longest** match. The loop runs at most 32 times,
**independent of the number of routes**.

Example: routes A = 10.0.0.0/8, B = 10.1.0.0/16, C = 10.1.2.0/24, D = 192.168.0.0/16.
Looking up `10.1.2.50` (`00001010.00000001.00000010.00110010`) sets best = A at depth 8, B at depth 16
and C at depth 24. The 25th bit (0) has no child, so the walk stops and the answer is **C**.
`192.168.0.0/16` is never visited.

## Complexity

| Operation | Time | Extra space |
|---|---|---|
| `insert` | O(L) ≤ 32 steps | ≤ L new nodes |
| `update`, `findExact` | O(L) | O(1) |
| `longestPrefixMatch` | O(W) = O(32) | O(1) (O(32) with a trace) |
| `routeCount`, `nodeCount`, `empty` | O(1) | – |

## Building

These files are part of the full project and depend on `RoutingEntry`, `Prefix` and `IPv4Address`
(Person 1). Build the complete project from its root folder:

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o routing_table
./routing_table --test
```

All 110 automatic checks pass, including the LPM tests (exact match, multiple matching prefixes,
longest-prefix selection, no match, default route, /32 host routes, overlapping prefixes, duplicates).
