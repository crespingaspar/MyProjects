#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

const int PORT = 6379;
const int BUFFER_SIZE = 4096;

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cout << "Connect failed" << std::endl;
        return -1;
    }
    std::cout << "Connected to MiniRedis! Type commands:" << std::endl;
    std::cout << "Examples: SET key value / GET key / DEL key / EXPIRE key 10 / TTL key / PING" << std::endl;

    char buffer[BUFFER_SIZE];
    std::string cmd;

    while (true) {
        std::cout << "> ";
        std::getline(std::cin, cmd);
        if (cmd == "exit") break;

        cmd += "\r\n";
        send(sock, cmd.c_str(), cmd.size(), 0);

        memset(buffer, 0, BUFFER_SIZE);
        recv(sock, buffer, BUFFER_SIZE, 0);
        std::cout << buffer;
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}