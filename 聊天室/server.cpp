#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <map>
#include <ctime>
#include <winsock2.h>
#include <ws2tcpip.h> 
#include <windows.h>
const int PORT = 8888;
const int BUFFER_SIZE = 1024;

std::vector<SOCKET> clients;
std::map<SOCKET, std::string> clientNames;
std::mutex clientsMutex;

// 获取当前时间字符串
std::string getTime() {
    time_t now = time(0);
    tm* ltm = localtime(&now);
    char buf[20];
    sprintf(buf, "%02d:%02d:%02d", ltm->tm_hour, ltm->tm_min, ltm->tm_sec);
    return std::string(buf);
}

// 广播消息给所有人（可选择是否包含发送者）
void broadcast(const std::string& message, SOCKET sender = INVALID_SOCKET) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (SOCKET client : clients) {
        if (client != sender) {
            send(client, message.c_str(), message.size(), 0);
        }
    }
}

void handleClient(SOCKET clientSocket) {
    char buffer[BUFFER_SIZE];

    // 1. 先接收客户端发来的用户名
    memset(buffer, 0, BUFFER_SIZE);
    int bytes = recv(clientSocket, buffer, BUFFER_SIZE, 0);
    if (bytes <= 0) {
        closesocket(clientSocket);
        return;
    }
    std::string username(buffer);

    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clientNames[clientSocket] = username;
    }

    // 2. 广播上线通知
    std::string joinMsg = "[" + getTime() + "] *** " + username + " joined the chat ***";
    std::cout << joinMsg << std::endl;
    broadcast(joinMsg, clientSocket);

    // 3. 循环接收消息
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE, 0);
        if (bytesReceived <= 0) break;

        std::string message = "[" + getTime() + "] " + username + ": " + std::string(buffer);
        std::cout << message << std::endl;
        broadcast(message, clientSocket);
    }

    // 4. 下线通知
    std::string leaveMsg = "[" + getTime() + "] *** " + username + " left the chat ***";
    std::cout << leaveMsg << std::endl;
    broadcast(leaveMsg, clientSocket);

    // 5. 清理
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.erase(std::remove(clients.begin(), clients.end(), clientSocket), clients.end());
        clientNames.erase(clientSocket);
    }
    closesocket(clientSocket);
}

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 10);

    std::cout << "=== Chat Server Started on port " << PORT << " ===" << std::endl;

    while (true) {
        sockaddr_in clientAddr;
        int clientAddrLen = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientAddrLen);
        if (clientSocket == INVALID_SOCKET) continue;

        {
            std::lock_guard<std::mutex> lock(clientsMutex);
            clients.push_back(clientSocket);
        }

        std::thread(handleClient, clientSocket).detach();
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}