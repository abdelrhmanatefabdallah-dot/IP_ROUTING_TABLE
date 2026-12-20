#ifndef IPV4_ADDRESS_H
#define IPV4_ADDRESS_H

#include <cstdint>
#include <string>

// Represents one IPv4 address as a single 32-bit unsigned integer.
//
// Example: "10.1.2.50" is stored as
//   00001010 00000001 00000010 00110010  (binary)
//   = 167838258                           (decimal)
//
// Bit index 0 is the MOST significant bit (the left-most bit of the first
// octet). The Binary Trie walks the address from bit 0 to bit 31, which is
// exactly the order in which a network prefix is written.
class IPv4Address {
public:
    static constexpr int kBitCount = 32;  // An IPv4 address always has 32 bits.

    IPv4Address();                         // 0.0.0.0
    explicit IPv4Address(std::uint32_t value);

    // Parses dotted-decimal text such as "192.168.1.10".
    // Rules: exactly 4 octets, digits only, each octet 0-255, no leading
    // zeros (e.g. "010" is rejected because it is ambiguous), no empty octets.
    // Returns true on success; otherwise returns false and explains why in
    // errorMessage. 'result' is only changed on success.
    static bool tryParse(const std::string& text, IPv4Address& result,
                         std::string& errorMessage);

    std::uint32_t toUInt() const;

    // Returns the bit (0 or 1) at position 'index', where index 0 is the
    // most significant bit. Precondition: 0 <= index < 32.
    int bitAt(int index) const;

    // "10.1.2.50"
    std::string toString() const;

    // "00001010.00000001.00000010.00110010"
    std::string toBinaryString() const;

    bool operator==(const IPv4Address& other) const;
    bool operator!=(const IPv4Address& other) const;

private:
    std::uint32_t value_;
};

#endif  // IPV4_ADDRESS_H
