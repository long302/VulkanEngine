#pragma once

#include<WinSock2.h>
#include <ws2tcpip.h>
#include<iostream>
#include<string>
#include<vector>
#include<sstream>

#pragma comment(lib, "ws2_32.lib")
class ServerUDP
{
private:
public:
	ServerUDP() {};
	~ServerUDP() {};
	bool Start()
	{
        WSADATA data_startup;
        if (WSAStartup(MAKEWORD(2, 2), &data_startup) != 0)
            return false;

        SOCKET server = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (server == INVALID_SOCKET) {
            WSACleanup();
            return false ;
        }

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(3090);
        addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            closesocket(server);
            WSACleanup();
            return false;
        }

        char buffer[1024];
        bool running = true;
        char ip[INET_ADDRSTRLEN];

        inet_ntop(AF_INET, &addr.sin_addr, ip, sizeof(ip));

        std::cout << "Server IP: " << ip << '\n';
        std::cout << "Server Port: " << ntohs(addr.sin_port) << '\n';
        while (running) {
            sockaddr_in client{};
            int clientLen = sizeof(client);
            int bytes = recvfrom(
                server,
                buffer,
                sizeof(buffer) - 1,
                0,
                (sockaddr*)&client,
                &clientLen
            );

            if (bytes == SOCKET_ERROR)
                continue;

            buffer[bytes] = '\0';
            std::cout << "Message: " << buffer << '\n';

            char ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &client.sin_addr, ip, sizeof(ip));

            std::cout << "IP: " << ip << '\n';
            std::cout << "Port: " << ntohs(client.sin_port) << '\n';
        }

        closesocket(server);
        WSACleanup();
        return true;
	}
};
#include <iphlpapi.h>
#pragma comment(lib, "iphlpapi.lib")

std::string GetIPV4()
{
    ULONG size = 15000;
    IP_ADAPTER_ADDRESSES* adapters = nullptr;

    ULONG result;
    do
    {
        adapters = (IP_ADAPTER_ADDRESSES*)malloc(size);
        if (!adapters)
            return "";

        result = GetAdaptersAddresses(
            AF_INET, 0, nullptr, adapters, &size
        );

        if (result == ERROR_BUFFER_OVERFLOW)
        {
            free(adapters);
            adapters = nullptr;
        }
    } while (result == ERROR_BUFFER_OVERFLOW);

    if (result != NO_ERROR)
    {
        free(adapters);
        return "";
    }

    std::string ip;

    for (auto adapter = adapters; adapter; adapter = adapter->Next)
    {
        if (adapter->OperStatus != IfOperStatusUp ||
            adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
            continue;

        for (auto unicast = adapter->FirstUnicastAddress;
            unicast; unicast = unicast->Next)
        {
            auto addr = reinterpret_cast<sockaddr_in*>(
                unicast->Address.lpSockaddr
                );

            char buffer[INET_ADDRSTRLEN]{};

            if (inet_ntop(AF_INET, &addr->sin_addr,
                buffer, sizeof(buffer)))
            {
                ip = buffer;
                break;
            }
        }

        if (!ip.empty())
            break;
    }

    free(adapters);
    return ip;
}
std::string GetBroadCastOf(const std::string& ip)
{
    std::stringstream ss(ip);
    std::vector<int> parts;
    std::string part;

    while (std::getline(ss, part, '.'))
    {
        try
        {
            size_t pos = 0;
            int value = std::stoi(part, &pos);

            if (pos != part.size() || value < 0 || value > 255)
                return "";

            parts.push_back(value);
        }
        catch (...)
        {
            return "";
        }
    }

    if (parts.size() != 4)
        return "";

    parts[3] = 255;

    return std::to_string(parts[0]) + "." +
        std::to_string(parts[1]) + "." +
        std::to_string(parts[2]) + "." +
        std::to_string(parts[3]);
}
int TestClient()
{
    WSADATA wsaData{};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        return 1;

    SOCKET client = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (client == INVALID_SOCKET) {
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(3090);
    server.sin_addr.s_addr = inet_addr("192.168.100.52");

    const char* message = "Hello from UDP Client!";

    int result = sendto(
        client,
        message,
        static_cast<int>(strlen(message)),
        0,
        reinterpret_cast<sockaddr*>(&server),
        sizeof(server)
    );

    if (result == SOCKET_ERROR) {
        std::cout << "Send failed: " << WSAGetLastError() << '\n';
    }
    else {
        std::cout << "Sent " << result << " bytes to "<< server.sin_addr.s_addr <<"3090\n";
    }

    closesocket(client);
    WSACleanup();

    return 0;
}