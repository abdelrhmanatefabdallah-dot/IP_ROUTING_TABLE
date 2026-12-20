#ifndef PREFIX_H
#define PREFIX_H

#include <cstdint>
#include <string>

#include "IPv4Address.h"

// A network prefix in CIDR notation, for example 10.1.0.0/16.
//
// The prefix length (0-32) says how many leading bits of the network address
// are significant. Only those bits are used as the path in the Binary Trie.
//
// Invariant: all host bits (the bits after the prefix length) are zero.
// "10.1.2.5/24" is rejected because 10.1.2.5 is a host inside 10.1.2.0/24,
// not a network address.
class Prefix {
public:
    static constexpr int kMaxLength = IPv4Address::kBitCount;  // 32

    Prefix();  // 0.0.0.0/0 (the default route)

    // Parses CIDR text such as "192.168.1.0/24".
    // Returns true on success; otherwise false with a reason in errorMessage.
    static bool tryParse(const std::string& text, Prefix& result, std::string& errorMessage);

    // Converts a prefix length into a subnet mask: /24 -> 255.255.255.0.
    static std::uint32_t maskForLength(int length);

    const IPv4Address& network() const;
    int length() const;

    IPv4Address subnetMask() const;
    IPv4Address firstAddress() const;  // Same as the network address.
    IPv4Address lastAddress() const;   // Network address with all host bits = 1.

    // Number of IPv4 addresses covered (2^(32 - length)). /0 covers 2^32,
    // which does not fit in 32 bits, so a 64-bit type is used.
    std::uint64_t addressCount() const;

    // True if 'address' belongs to this network.
    bool contains(const IPv4Address& address) const;

    // "10.1.0.0/16"
    std::string toString() const;

    // Only the significant bits, grouped by octet: "00001010.00000001" for /16.
    std::string toBitString() const;

    bool operator==(const Prefix& other) const;
    bool operator!=(const Prefix& other) const;

private:
    // Private: only tryParse can build a prefix, so the invariant always holds.
    Prefix(const IPv4Address& network, int length);

    IPv4Address network_;
    int length_;
};

#endif  // PREFIX_H
