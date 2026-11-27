#pragma once
#include<iostream>
#include<WinSock2.h>
#include <ws2tcpip.h>
#include<string>
#pragma comment(lib, "Ws2_32.lib")
class Socket
{
private:

public:

	Socket() = default;
	~Socket() = default;
	void Run()
	{
		WORD word = MAKEWORD(2,2);
		WSADATA data;
		WSAStartup(word,&data);
		int family = AF_INET;
		SOCKET client = socket(family, SOCK_DGRAM, IPPROTO_UDP);
		std::string str{ ";B23DCCN506;qUGpF3BT" };
		sockaddr_in addr;
		addr.sin_family = family;
		addr.sin_port = htons(2207);
		inet_pton(family, "36.50.135.242", &addr.sin_addr);
		sendto(client, reinterpret_cast<const char*>(str.c_str()), str.size(), 0, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
		std::string recv_string;
		int n = 1024;
		char* recv_byte = new char[n];
		int received = recv(client, recv_byte, n, 0);
		if (received <= 0) std::cout << "Dont received anything\n";
		recv_string = std::string(recv_byte,n);
		std::cout << recv_string << std::endl;
		closesocket(client);
		delete[] recv_byte;
		WSACleanup();
	}
};
