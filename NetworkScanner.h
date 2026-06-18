#pragma once

#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <string>
#include <vector>
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>

struct ScanResult {
    std::string ip;
    std::string computerName;
    bool isAlive;
};

class NetworkScanner {
private:
    std::string my_ip;

    static const unsigned char netbiosRequest[50];

    std::string get_name_via_dns(const std::string& ip_address);
    std::string get_name_via_netbios(const std::string& ip_address);
    std::string get_computer_name_by_ip(const std::string& ip_address);
    bool ping_host(const std::string& ip_address);

public:
    NetworkScanner();
    ~NetworkScanner();

    std::string get_my_ip();
    bool validate_ip_range(const std::string& startip, const std::string& endip, std::string& errorMsg);
    bool validate_range_value(int range, std::string& errorMsg);
    ScanResult scan_single_ip(const std::string& ip);
    void get_scan_range(const std::string& startip, const std::string& endip, std::vector<std::string>& ipList);
    void get_scan_range_around(const std::string& ip, int range, std::vector<std::string>& ipList);
};