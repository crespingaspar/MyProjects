#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "lru_cache.hpp"
#include "command_handler.hpp"

#pragma comment(lib, "ws2_32.lib")

const int PORT = 6379;
const int BUFFER_SIZE = 4096;

LRUCache cache(10000);
CommandHandler handler(cache);

void handleClient(SOCKET clientSocket) {
    char buffer[BUFFER_SIZE];
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes = recv(clientSocket, buffer, BUFFER_SIZE, 0);
        if (bytes <= 0) break;

        std::string input(buffer);
        std::string response = handler.handle(input);
        send(clientSocket, response.c_str(), response.size(), 0);
    }
    closesocket(clientSocket);
}

int main() {
    SetConsoleOutputCP(65001);

    // 启动时加载持久化数据
    if (handler.load()) {
        std::cout << "Loaded data from dump.rdb" << std::endl;
    }

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 10);

    std::cout << "MiniRedis started on port " << PORT << std::endl;
    std::cout << "Commands: SET GET DEL EXPIRE TTL DBSIZE SAVE PING" << std::endl;

    while (true) {
        sockaddr_in clientAddr;
        int len = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &len);
        if (clientSocket == INVALID_SOCKET) continue;
        std::cout << "Client connected" << std::endl;
        std::thread(handleClient, clientSocket).detach();
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}