#include "Prefix.h"

#include "StringUtils.h"

Prefix::Prefix() : network_(), length_(0) {}

Prefix::Prefix(const IPv4Address& network, int length) : network_(network), length_(length) {}

bool Prefix::tryParse(const std::string& text, Prefix& result, std::string& errorMessage) {
    const std::string input = StringUtils::trim(text);
    if (input.empty()) {
        errorMessage = "CIDR prefix is empty. Expected a format like 192.168.1.0/24.";
        return false;
    }

    const std::size_t slash = input.find('/');
    if (slash == std::string::npos) {
        errorMessage = "'" + input + "' is missing the prefix length. Expected a format like 192.168.1.0/24.";
        return false;
    }
    if (input.find('/', slash + 1) != std::string::npos) {
        errorMessage = "'" + input + "' contains more than one '/'.";
        return false;
    }

    // 1) Validate the address part.
    IPv4Address address;
    std::string addressError;
    if (!IPv4Address::tryParse(input.substr(0, slash), address, addressError)) {
        errorMessage = "Invalid network address: " + addressError;
        return false;
    }

    // 2) Validate the prefix length part (must be a whole number 0-32).
    const std::string lengthText = input.substr(slash + 1);
    if (!StringUtils::isAllDigits(lengthText)) {
        errorMessage = "Prefix length '" + lengthText + "' is not a whole number between 0 and 32.";
        return false;
    }
    if (lengthText.size() > 2 || (lengthText.size() == 2 && lengthText[0] == '0')) {
        errorMessage = "Prefix length '" + lengthText + "' is invalid. It must be between 0 and 32.";
        return false;
    }
    const int length = std::stoi(lengthText);
    if (length > kMaxLength) {
        errorMessage = "Prefix length /" + lengthText + " is invalid. It must be between 0 and 32.";
        return false;
    }

    // 3) Host bits must be zero, otherwise the text does not name a network.
    const std::uint32_t mask = maskForLength(length);
    if ((address.toUInt() & ~mask) != 0) {
        const IPv4Address correctNetwork(address.toUInt() & mask);
        errorMessage = "'" + input + "' has host bits set, so it is not a network address. Did you mean " +
                       correctNetwork.toString() + "/" + std::to_string(length) + "?";
        return false;
    }

    result = Prefix(address, length);
    return true;
}

std::uint32_t Prefix::maskForLength(int length) {
    // Shifting a 32-bit value by 32 is undefined behaviour in C++,
    // so /0 is handled separately.
    if (length <= 0) {
        return 0u;
    }
    return 0xFFFFFFFFu << (kMaxLength - length);
}

const IPv4Address& Prefix::network() const {
    return network_;
}

int Prefix::length() const {
    return length_;
}

IPv4Address Prefix::subnetMask() const {
    return IPv4Address(maskForLength(length_));
}

IPv4Address Prefix::firstAddress() const {
    return network_;
}

IPv4Address Prefix::lastAddress() const {
    return IPv4Address(network_.toUInt() | ~maskForLength(length_));
}

std::uint64_t Prefix::addressCount() const {
    return std::uint64_t{1} << (kMaxLength - length_);
}

bool Prefix::contains(const IPv4Address& address) const {
    const std::uint32_t mask = maskForLength(length_);
    return (address.toUInt() & mask) == network_.toUInt();
}

std::string Prefix::toString() const {
    return network_.toString() + "/" + std::to_string(length_);
}

std::string Prefix::toBitString() const {
    if (length_ == 0) {
        return "(empty - matches every address)";
    }
    std::string bits;
    for (int i = 0; i < length_; ++i) {
        if (i > 0 && i % 8 == 0) {
            bits += '.';
        }
        bits += static_cast<char>('0' + network_.bitAt(i));
    }
    return bits;
}

bool Prefix::operator==(const Prefix& other) const {
    return network_ == other.network_ && length_ == other.length_;
}

bool Prefix::operator!=(const Prefix& other) const {
    return !(*this == other);
}
