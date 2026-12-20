# IPv4 Addresses, CIDR Prefixes and Input Validation

**Project 24 – IP Routing Table (Longest Prefix Match) using a Binary Trie**
SWE210 Data Structures and Algorithms – Fall 2026

**My part (Person 1 of 4):** turn the text the user types (`10.1.2.50`, `10.1.0.0/16`) into clean
32-bit values that the Binary Trie can walk bit by bit, and reject every invalid input with a clear message.

## Files

| File | Contents |
|---|---|
| `include/IPv4Address.h`, `src/IPv4Address.cpp` | 32-bit address: parsing and validation, `bitAt`, conversion to dotted text and binary text |
| `include/Prefix.h`, `src/Prefix.cpp` | CIDR prefix: parsing and validation, subnet mask, address range, `contains` |
| `include/RoutingEntry.h`, `src/RoutingEntry.cpp` | One route: prefix + next hop + interface |
| `include/StringUtils.h`, `src/StringUtils.cpp` | `trim`, `isAllDigits`, `toLower` helpers |

The trie (Person 2 and Person 3) only ever receives objects built by these classes, so it can never contain invalid data.

## 1. Text to a 32-bit number – `IPv4Address::tryParse`

The address is split at the dots. Each octet must be non-empty, contain digits only, have at most
3 digits, have no leading zero (`010` is ambiguous because some systems read it as octal) and be ≤ 255.
There must be exactly 4 octets. Each valid octet is appended with a shift:

```
value = (value << 8) | octet

10.1.2.50:
  10  → 00001010
  1   → 00001010 00000001
  2   → 00001010 00000001 00000010
  50  → 00001010 00000001 00000010 00110010   = 167,838,258
```

`tryParse` returns `bool` and an error message instead of throwing, so invalid input can never crash the program.
Examples that are rejected: `256.1.1.1`, `1.2.3`, `1.2.3.4.5`, `a.b.c.d`, `1..2.3`, `01.2.3.4`, empty input.

## 2. Reading one bit – `bitAt`, used at every trie step

```cpp
int IPv4Address::bitAt(int index) const {
    return static_cast<int>((value_ >> (31 - index)) & 1u);
}
```
Bit index 0 is the **left-most** (most significant) bit, because prefixes are counted from the left
(`/8` = the first 8 bits). Shifting right by `31 − index` moves the wanted bit to the last position,
and `& 1` keeps only that bit. The trie uses it to choose `children[0]` or `children[1]`.

## 3. CIDR prefixes – `Prefix::tryParse`

Validation in three steps:
1. Exactly one `/`, and a valid IPv4 address before it.
2. The length is digits only, 0–32, with no leading zero (`/33`, `/-1`, `/08`, `/abc` are rejected).
3. **The host bits must be zero.** `10.1.2.5/24` does not name a network, so the program answers
   *"Did you mean 10.1.2.0/24?"*.

```cpp
std::uint32_t Prefix::maskForLength(int length) {
    if (length <= 0) return 0u;                 // shifting a 32-bit value by 32 is undefined in C++
    return 0xFFFFFFFFu << (32 - length);        // /24 → 255.255.255.0
}
```

* `subnetMask()` gives the mask as an address (`/24` → `255.255.255.0`).
* `lastAddress()` = network OR (NOT mask): all host bits set to 1. It is used for the "Address Range" column.
* `addressCount()` = 2^(32 − length) as `uint64_t`, because `/0` covers 2³² addresses, which does not fit in 32 bits.
* `contains(address)` = `(address & mask) == network`.
* **The constructor is private.** The only way to create a `Prefix` is `tryParse`, so every prefix in
  the program is guaranteed to be valid (encapsulation).

## 4. RoutingEntry

It stores `prefix_`, `nextHop_` and `interfaceName_`. A next hop of `0.0.0.0` means the network is
*directly connected* to the interface and is shown as `direct`.
`toString()` gives text such as `10.1.2.0/24 via 10.255.2.1 on eth3`.

## 5. StringUtils

* `trim` removes spaces and tabs around the input, so `"  10.0.0.1  "` is accepted.
* `isAllDigits` uses `std::isdigit` with an `unsigned char` cast, because passing a negative `char` is undefined behaviour.
* `toLower` is used for the y/n answer in the menu.

## Complexity

All operations are O(1). Input text is at most about 18 characters, and every bit operation is a
single CPU instruction. Each `IPv4Address` uses 4 bytes.

## Building

These files are part of the full project. Build the complete project from its root folder:

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o routing_table
./routing_table --test
```

All 110 automatic checks pass. Test 13 (19 invalid-IPv4 checks) and Test 14 (16 invalid-CIDR checks)
test this part directly.
