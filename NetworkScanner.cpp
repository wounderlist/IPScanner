#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include "NetworkScanner.h"
#include "IPAddress.h"
#include <iostream>
#include <vector>
#include <sstream>
#include <algorithm>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <commctrl.h>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "comctl32.lib")

const unsigned char NetworkScanner::netbiosRequest[50] = {
    0x80, 0x94, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x20, 0x43, 0x4b, 0x41,
    0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41,
    0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41,
    0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41,
    0x41, 0x41, 0x41, 0x41, 0x41, 0x00, 0x00, 0x21,
    0x00, 0x01
};

NetworkScanner::NetworkScanner() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    my_ip = get_my_ip();
}

NetworkScanner::~NetworkScanner() {
    WSACleanup();
}

std::string NetworkScanner::get_my_ip() {
    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) == 0) {
        struct addrinfo hints, * info = NULL;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        if (getaddrinfo(hostname, NULL, &hints, &info) == 0 && info != NULL) {
            struct sockaddr_in* addr = (struct sockaddr_in*)info->ai_addr;
            char ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &(addr->sin_addr), ip, INET_ADDRSTRLEN);
            freeaddrinfo(info);
            return std::string(ip);
        }
        if (info) freeaddrinfo(info);
    }
    return "127.0.0.1";
}

std::string NetworkScanner::get_name_via_dns(const std::string& ip_address) {
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;

    if (inet_pton(AF_INET, ip_address.c_str(), &sa.sin_addr) != 1) {
        return "";
    }

    char hostname[NI_MAXHOST];
    memset(hostname, 0, sizeof(hostname));

    if (getnameinfo((struct sockaddr*)&sa, sizeof(sa), hostname, sizeof(hostname),
        NULL, 0, NI_NAMEREQD) == 0) {
        return std::string(hostname);
    }
    return "";
}

std::string NetworkScanner::get_name_via_netbios(const std::string& ip_address) {
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) return "";

    int timeout = 3000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(137);

    if (inet_pton(AF_INET, ip_address.c_str(), &addr.sin_addr) != 1) {
        closesocket(sock);
        return "";
    }

    if (sendto(sock, (const char*)netbiosRequest, sizeof(netbiosRequest), 0,
        (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(sock);
        return "";
    }

    char buffer[1024];
    memset(buffer, 0, sizeof(buffer));

    struct sockaddr_in fromAddr;
    int fromLen = sizeof(fromAddr);

    int bytesReceived = recvfrom(sock, buffer, sizeof(buffer), 0,
        (struct sockaddr*)&fromAddr, &fromLen);
    closesocket(sock);

    if (bytesReceived < 90) return "";

    unsigned char nameCount = (unsigned char)buffer[56];
    if (nameCount > 20) nameCount = 20;

    for (int i = 0; i < nameCount; i++) {
        int nameOffset = 57 + (i * 18);
        if (nameOffset + 16 >= sizeof(buffer)) break;

        unsigned char flags2 = buffer[nameOffset + 16];
        if ((flags2 & 0x80) == 0) {
            char name[17] = { 0 };
            memcpy(name, &buffer[nameOffset], 15);
            std::string computerName(name);
            computerName.erase(computerName.find_last_not_of(" \0") + 1);
            if (!computerName.empty()) return computerName;
        }
    }
    return "";
}

std::string NetworkScanner::get_computer_name_by_ip(const std::string& ip_address) {
    std::string name = get_name_via_dns(ip_address);
    if (!name.empty()) return name;
    name = get_name_via_netbios(ip_address);
    if (!name.empty()) return name;
    return "Not available";
}

bool NetworkScanner::ping_host(const std::string& ip_address) {
    HANDLE hIcmpFile = IcmpCreateFile();
    if (hIcmpFile == INVALID_HANDLE_VALUE) return false;

    unsigned long ip = INADDR_NONE;
    struct in_addr addr;
    if (inet_pton(AF_INET, ip_address.c_str(), &addr) == 1) {
        ip = addr.s_addr;
    }

    if (ip == INADDR_NONE) {
        IcmpCloseHandle(hIcmpFile);
        return false;
    }

    char SendData[] = "Test";
    DWORD ReplySize = sizeof(ICMP_ECHO_REPLY) + sizeof(SendData);
    std::vector<char> ReplyBuffer(ReplySize);

    DWORD result = IcmpSendEcho(
        hIcmpFile, ip, SendData, sizeof(SendData),
        NULL, ReplyBuffer.data(), ReplySize, 1000
    );

    IcmpCloseHandle(hIcmpFile);
    return result > 0;
}

bool NetworkScanner::validate_ip_range(const std::string& startip, const std::string& endip, std::string& errorMsg) {
    IPAddress startAddr, endAddr;

    if (!startAddr.parse(startip)) {
        errorMsg = "Invalid start IP address format.\nFirst three octets: 0-255, Last octet: 1-254";
        return false;
    }

    if (!endAddr.parse(endip)) {
        errorMsg = "Invalid end IP address format.\nFirst three octets: 0-255, Last octet: 1-254";
        return false;
    }

    if (!(startAddr < endAddr) && !(startAddr == endAddr)) {
        errorMsg = "Start IP must be less than or equal to End IP";
        return false;
    }

    return true;
}

bool NetworkScanner::validate_range_value(int range, std::string& errorMsg) {
    if (range <= 0) {
        errorMsg = "Range must be greater than 0";
        return false;
    }
    if (range > 255) {
        errorMsg = "Range must be less than or equal to 255";
        return false;
    }
    return true;
}

ScanResult NetworkScanner::scan_single_ip(const std::string& ip) {
    ScanResult result;
    result.ip = ip;
    result.isAlive = false;
    result.computerName = "Not available";

    try {
        if (ping_host(ip)) {
            result.isAlive = true;
            result.computerName = get_computer_name_by_ip(ip);
        }
    }
    catch (...) {
        // Игнорируем ошибки сканирования отдельного IP
    }

    return result;
}

void NetworkScanner::get_scan_range(const std::string& startip, const std::string& endip, std::vector<std::string>& ipList) {
    IPAddress startAddr, endAddr;
    if (!startAddr.parse(startip) || !endAddr.parse(endip)) return;

    ipList.clear();
    for (IPAddress current = startAddr; current <= endAddr; ++current) {
        ipList.push_back(current.toString());
    }
}

void NetworkScanner::get_scan_range_around(const std::string& ip, int range, std::vector<std::string>& ipList) {
    IPAddress center;
    if (!center.parse(ip)) return;

    IPAddress startIP = center - range;
    IPAddress endIP = center + range;
    get_scan_range(startIP.toString(), endIP.toString(), ipList);
}