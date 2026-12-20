# IP Routing Table (Longest Prefix Match) using a Binary Trie

**SWE210 Data Structures and Algorithms – Fall 2026 – Project 24 (Difficulty: Difficult)**

> *"Each bit of the IP address is a branch, so longest-prefix match is found in O(address length)."*

## 1. Overview

This console program simulates the forwarding decision of an IP router. It stores IPv4 routes
(`network/prefix-length → next hop, interface`) in a **Binary Trie** and, for any destination
address, finds the **most specific matching route** (Longest Prefix Match) by walking the
address's 32 bits from the root of the trie.

Example from the assignment:

| Route | Interface |
|---|---|
| 10.0.0.0/8 | A |
| 10.1.0.0/16 | B |
| 10.1.2.0/24 | C |
| 192.168.0.0/16 | D |

Lookup `10.1.2.50` → matches A, B and C → **C** wins because `/24` is the longest prefix.

## 2. Objectives

* Implement a binary trie keyed by IPv4 prefix bits as the **core** data structure (no hash map or
  list is used for storing or searching routes).
* Perform insertion, deletion, update and longest prefix match in **at most 32 bit steps**.
* Validate all user input and never crash on bad input.
* Prove correctness with documented automatic tests.

## 3. Features

| Menu | Feature |
|---|---|
| 1 | **Insert** a route in CIDR notation with next hop and interface; rejects duplicates and invalid input |
| 2 | **Longest Prefix Match** with a step-by-step trace (binary address, every matching prefix on the path, bits examined, decision) |
| 3 | **Delete** a route; frees nodes that are no longer needed and keeps nodes used by other prefixes |
| 4 | **Update** the next hop / interface of an existing route (Enter keeps the current value) |
| 5 | **Display** the routing table: CIDR, subnet mask, length, next hop, interface, address range |
| 6 | **Statistics**: routes, nodes, leaves, max depth, memory, routes per prefix length, pruning check |
| 7 | **Run automatic tests**: 110 checks with input / expected / actual / PASS |
| 8 | Exit |

Also: optional sample routing table at start-up, default route `0.0.0.0/0`, `/32` host routes,
directly connected routes (next hop `0.0.0.0` shown as `direct`), and `routing_table --test` for
non-interactive testing.

## 4. Technologies

* C++17, standard library only (`<memory>`, `<string>`, `<vector>`, `<array>`, `<iostream>`, `<iomanip>`, `<random>` for tests)
* `std::unique_ptr` for automatic, leak-free memory management
* CMake (optional) or a plain `g++` command / Makefile
* Verified with g++ 13, clang++, Valgrind, AddressSanitizer/UBSan

## 5. Project structure

```
IPRoutingTable/
├── CMakeLists.txt          build with CMake (+ ctest target)
├── Makefile                build with make
├── README.md               this file
├── include/                declarations (.h)
│   ├── StringUtils.h       trim / digit checks
│   ├── IPv4Address.h       32-bit address, parsing, bit access
│   ├── Prefix.h            CIDR prefix, masks, validation
│   ├── RoutingEntry.h      prefix + next hop + interface
│   ├── TrieNode.h          node: children[2], isRoute, route
│   ├── BinaryTrie.h        THE data structure (insert, LPM, delete, update, traversal, stats)
│   ├── RoutingTable.h      validation + messages + formatted output
│   ├── TestRunner.h        automatic tests
│   └── ConsoleMenu.h       text menu
├── src/                    implementations (.cpp) + main.cpp
└── docs/
    ├── 01_Requirements_Checklist.md
    ├── 02_Design_and_Data_Structure.md   architecture, trie explanation, pseudocode
    ├── 03_Complexity_Analysis.md
    ├── 04_Testing_Report.md              every check with input/expected/actual
    ├── 05_Presentation_Guide.md          talk outline, demo script, 20 Q&A
    ├── test_output.txt                   raw output of ./routing_table --test
    ├── sample_menu_session.txt           example interactive session
    └── diagrams/                         class diagram + trie figures (PNG, SVG, Graphviz source)
```

## 6. Data structure in one page

```cpp
struct TrieNode {
    std::unique_ptr<TrieNode> children[2]; // [0] next bit = 0, [1] next bit = 1
    bool isRoute = false;                  // a prefix ends here
    RoutingEntry route;                    // its next hop and interface
};
```

* The **path** from the root spells the prefix bits; the node at depth L is the prefix of length L.
* The **root** is the empty prefix = default route `0.0.0.0/0`.
* **Insert**: follow L bits, creating missing nodes; mark the last node.
* **LPM**: follow the destination's bits; each time a node has `isRoute`, remember it; stop when the
  child is missing or after 32 bits; the remembered route is the longest match.
* **Delete**: recursively clear the flag, then free children that have neither a route nor children.
* **Update**: find the exact node and replace its route data.

Full explanation with diagrams and pseudocode: [`docs/02_Design_and_Data_Structure.md`](docs/02_Design_and_Data_Structure.md).
Class diagram: [`docs/diagrams/class_diagram.png`](docs/diagrams/class_diagram.png).

## 7. Compile

Any one of these (run from the `IPRoutingTable` folder):

**g++ (Linux / macOS / Windows MinGW):**
```bash
g++ -std=c++17 -Wall -Wextra -O2 -Iinclude src/*.cpp -o routing_table
```
(Windows Command Prompt does not expand `src/*.cpp`; use PowerShell, or list the 9 files, or use CMake.)

**Make:**
```bash
make          # builds ./routing_table
make test     # builds and runs the automatic tests
```

**CMake (any OS, any IDE):**
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build      # optional
```

**Visual Studio:** *File → Open → CMake…* and choose `CMakeLists.txt`, or create an empty C++ console
project, add all files from `src/` and `include/`, set *C++ Language Standard* to C++17 and add
`include` to *Additional Include Directories*.

**Code::Blocks / Dev-C++:** create a console project, add all `.cpp` and `.h` files, enable
`-std=c++17` and add `include` to the compiler search directories.

**CLion / VS Code (CMake Tools):** open the folder; it detects `CMakeLists.txt` automatically.

## 8. Run

```bash
./routing_table            # interactive menu   (Windows: routing_table.exe)
./routing_table --test     # run all tests, exit code 0 if everything passes
./routing_table --help
```

## 9. Example usage

```
Load a sample routing table for demonstration? (y/n): y
Sample routing table loaded (9 routes).
Choose an option (1-8): 2
Destination IPv4 address: 10.1.2.50

Destination      : 10.1.2.50
In binary        : 00001010.00000001.00000010.00110010
Trie walk        : 25 of 32 bits examined, walk ended at depth 24 (no child for the next bit)
Matching prefixes on the path (shortest -> longest):
     0.0.0.0/0           next hop 203.0.113.1     eth0
     10.0.0.0/8          next hop 10.255.0.1      eth1
     10.1.0.0/16         next hop 10.255.1.1      eth2
  >> 10.1.2.0/24         next hop 10.255.2.1      eth3   <== LONGEST MATCH
Prefix bits      : 00001010.00000001.00000010
Result           : Forward to next hop 10.255.2.1 via interface eth3 (matched 10.1.2.0/24).
```

Input rules: addresses are dotted decimal (`192.168.1.10`, each octet 0–255, no leading zeros);
prefixes are CIDR (`192.168.1.0/24`, length 0–32, host bits must be 0); use next hop `0.0.0.0` for a
directly connected network; interface names are 1–20 characters (letters, digits, `. / : _ -`).

## 10. Time and space complexity

W = 32 (address bits), L = prefix length ≤ 32, N = routes, T = trie nodes ≤ 1 + 32N.

| Operation | Complexity |
|---|---|
| Insert | O(L) ≤ 32 steps |
| Longest Prefix Match | O(W) ≤ 32 steps |
| Delete (incl. pruning) | O(L) |
| Update | O(L) |
| Display all routes | O(T + N) = O(W·N) |
| Statistics | O(T) |
| Route / node count | O(1) |
| Space | O(W·N) nodes worst case |

Details: [`docs/03_Complexity_Analysis.md`](docs/03_Complexity_Analysis.md).

## 11. Testing results

`./routing_table --test` → **110 checks, 110 passed, 0 failed.** The 16 required test cases
(single insert, exact match, multiple matches, longest selection, no match, default route, /32 host,
overlapping prefixes, delete, delete with children, update, duplicates, invalid IPs, invalid CIDR,
empty table, many entries) plus deletion edge cases, boundary addresses, display order and a
randomized comparison against brute-force search (40,000 lookups, 0 mismatches).
Valgrind: no leaks; ASan/UBSan: clean; 0 compiler warnings with `-Wall -Wextra -Wpedantic -Wconversion`.

Full report: [`docs/04_Testing_Report.md`](docs/04_Testing_Report.md).

## 12. Mandatory requirements vs. extra improvements

* **Mandatory** (assignment line + project prompt): binary trie core; insert/LPM/delete/update/
  display/validation/statistics; node fields; 8-option menu; 16 test cases; deliverables 1–7.
* **Extras we added**: lookup trace, sample table loader, subnet mask & address range columns,
  routes-per-length histogram and pruning check, randomized brute-force cross-check, `--test` mode and CMake/ctest.

See [`docs/01_Requirements_Checklist.md`](docs/01_Requirements_Checklist.md) for the full checklist and the assumptions made
(no grading rubric was provided).

## 13. Deliverables map

| Deliverable | Location |
|---|---|
| 1 – Complete C++ project | `include/`, `src/`, `CMakeLists.txt`, `Makefile` |
| 2 – Class diagram | `docs/diagrams/class_diagram.png` (+ `.svg`, `.dot` source) |
| 3 – Data structure explanation | `docs/02_Design_and_Data_Structure.md` §3 + trie diagrams |
| 4 – Pseudocode | `docs/02_Design_and_Data_Structure.md` §3.5–3.8 |
| 5 – Testing documentation | `docs/04_Testing_Report.md`, `docs/test_output.txt` |
| 6 – README | this file |
| 7 – Presentation preparation | `docs/05_Presentation_Guide.md` |
| All documents in one file | `IPRouting_Trie_Project_Report.docx` / `.pdf` |

## 14. Submitting

1. Build once and run `routing_table --test` to confirm "ALL TESTS PASSED" on your machine.
2. Delete build outputs (`build/`, `routing_table`, `routing_table.exe`) – `make clean` does this.
3. Zip the whole `IPRoutingTable` folder and submit it (plus the report PDF if a report is requested).
