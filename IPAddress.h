#pragma once

#include <vector>
#include <string>

class IPAddress {
private:
    std::vector<int> octets;

public:
    IPAddress();
    IPAddress(const std::vector<int>& oct);

    bool parse(const std::string& ip_str);
    std::string toString() const;
    const std::vector<int>& getOctets() const;

    IPAddress operator+(int offset) const;
    IPAddress operator-(int offset) const;
    bool operator<(const IPAddress& other) const;
    bool operator==(const IPAddress& other) const;
    IPAddress& operator++();
    bool operator<=(const IPAddress& other) const;
    bool isValidRange() const;
};