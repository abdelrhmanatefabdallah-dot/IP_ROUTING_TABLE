#include "IPv4Address.h"

#include "StringUtils.h"

IPv4Address::IPv4Address() : value_(0) {}

IPv4Address::IPv4Address(std::uint32_t value) : value_(value) {}

bool IPv4Address::tryParse(const std::string& text, IPv4Address& result,
                           std::string& errorMessage) {
    const std::string input = StringUtils::trim(text);
    if (input.empty()) {
        errorMessage = "IP address is empty.";
        return false;
    }

    std::uint32_t value = 0;
    int octetCount = 0;
    std::size_t start = 0;

    while (true) {
        const std::size_t dot = input.find('.', start);
        const std::string octetText =
            (dot == std::string::npos) ? input.substr(start) : input.substr(start, dot - start);

        ++octetCount;
        if (octetCount > 4) {
            errorMessage = "'" + input + "' has more than 4 octets.";
            return false;
        }
        if (octetText.empty()) {
            errorMessage = "'" + input + "' contains an empty octet.";
            return false;
        }
        if (!StringUtils::isAllDigits(octetText)) {
            errorMessage = "'" + input + "' contains an invalid character in octet '" +
                           octetText + "' (only digits 0-9 are allowed).";
            return false;
        }
        if (octetText.size() > 3) {
            errorMessage = "Octet '" + octetText + "' is out of range (0-255).";
            return false;
        }
        if (octetText.size() > 1 && octetText[0] == '0') {
            errorMessage = "Octet '" + octetText + "' has a leading zero, which is not allowed.";
            return false;
        }

        const int octet = std::stoi(octetText);  // Safe: at most 3 digits.
        if (octet > 255) {
            errorMessage = "Octet '" + octetText + "' is out of range (0-255).";
            return false;
        }

        // Shift the previous octets left by 8 bits and append this one.
        value = (value << 8) | static_cast<std::uint32_t>(octet);

        if (dot == std::string::npos) {
            break;
        }
        start = dot + 1;
    }

    if (octetCount != 4) {
        errorMessage = "'" + input + "' must contain exactly 4 octets (found " +
                       std::to_string(octetCount) + ").";
        return false;
    }

    result = IPv4Address(value);
    return true;
}

std::uint32_t IPv4Address::toUInt() const {
    return value_;
}

int IPv4Address::bitAt(int index) const {
    // Bit 0 is the most significant bit, so shift right by (31 - index)
    // and keep only the lowest bit.
    return static_cast<int>((value_ >> (kBitCount - 1 - index)) & 1u);
}

std::string IPv4Address::toString() const {
    return std::to_string((value_ >> 24) & 0xFFu) + "." +
           std::to_string((value_ >> 16) & 0xFFu) + "." +
           std::to_string((value_ >> 8) & 0xFFu) + "." +
           std::to_string(value_ & 0xFFu);
}

std::string IPv4Address::toBinaryString() const {
    std::string bits;
    bits.reserve(35);  // 32 bits + 3 dots
    for (int i = 0; i < kBitCount; ++i) {
        if (i > 0 && i % 8 == 0) {
            bits += '.';
        }
        bits += static_cast<char>('0' + bitAt(i));
    }
    return bits;
}

bool IPv4Address::operator==(const IPv4Address& other) const {
    return value_ == other.value_;
}

bool IPv4Address::operator!=(const IPv4Address& other) const {
    return !(*this == other);
}
