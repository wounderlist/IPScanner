#include "IPAddress.h"
#include <sstream>
#include <stdexcept>

IPAddress::IPAddress() : octets(4, 0) {}

IPAddress::IPAddress(const std::vector<int>& oct) : octets(oct) {}

bool IPAddress::parse(const std::string& ip_str) {
    std::vector<int> temp;
    std::stringstream ss(ip_str);
    std::string octet;

    while (std::getline(ss, octet, '.')) {
        try {
            int val = std::stoi(octet);
            if (temp.size() < 3) {
                if (val < 0 || val > 255) return false;
            }
            else {
                if (val < 1 || val > 254) return false;
            }
            temp.push_back(val);
        }
        catch (...) {
            return false;
        }
    }

    if (temp.size() != 4) return false;
    octets = temp;
    return true;
}

std::string IPAddress::toString() const {
    std::stringstream ss;
    for (size_t i = 0; i < octets.size(); i++) {
        if (i > 0) ss << ".";
        ss << octets[i];
    }
    return ss.str();
}

const std::vector<int>& IPAddress::getOctets() const {
    return octets;
}

IPAddress IPAddress::operator+(int offset) const {
    IPAddress result = *this;
    int total = octets[3] + offset;
    if (total > 254) result.octets[3] = 254;
    else if (total < 1) result.octets[3] = 1;
    else result.octets[3] = total;
    return result;
}

IPAddress IPAddress::operator-(int offset) const {
    IPAddress result = *this;
    int total = octets[3] - offset;
    if (total < 1) result.octets[3] = 1;
    else if (total > 254) result.octets[3] = 254;
    else result.octets[3] = total;
    return result;
}

bool IPAddress::operator<(const IPAddress& other) const {
    for (int i = 0; i < 4; i++) {
        if (octets[i] != other.octets[i])
            return octets[i] < other.octets[i];
    }
    return false;
}

bool IPAddress::operator==(const IPAddress& other) const {
    for (int i = 0; i < 4; i++) {
        if (octets[i] != other.octets[i])
            return false;
    }
    return true;
}

IPAddress& IPAddress::operator++() {
    for (int i = 3; i >= 0; i--) {
        if (i == 3) {
            if (octets[i] < 254) { octets[i]++; break; }
            else { octets[i] = 1; }
        }
        else {
            if (octets[i] < 255) { octets[i]++; break; }
            else { octets[i] = 0; }
        }
    }
    return *this;
}

bool IPAddress::operator<=(const IPAddress& other) const {
    return !(other < *this);
}

bool IPAddress::isValidRange() const {
    for (int octet : octets) {
        if (octet < 0 || octet > 255) return false;
    }
    return octets[3] >= 1 && octets[3] <= 254;
}