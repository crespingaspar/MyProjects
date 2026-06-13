#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>

const int PORT = 8888;
const int BUFFER_SIZE = 1024;

SOCKET clientSocket;
bool running = true;

void receiveMessages() {
    char buffer[BUFFER_SIZE];
    while (running) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE, 0);
        if (bytesReceived <= 0) {
            std::cout << "\nDisconnected from server" << std::endl;
            running = false;
            break;
        }
        std::cout << "\n" << buffer << "\n[You]: " << std::flush;
    }
}

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cout << "Connect failed" << std::endl;
        return -1;
    }

    // 输入用户名并发送给服务端
    std::string username;
    std::cout << "Enter your username: ";
    std::getline(std::cin, username);
    send(clientSocket, username.c_str(), username.size(), 0);

    std::cout << "=== Welcome to the chat, " << username << "! ===" << std::endl;
    std::cout << "Type messages and press Enter. Type 'exit' to quit." << std::endl;

    // 启动接收线程
    std::thread recvThread(receiveMessages);
    recvThread.detach();

    // 主线程发送消息
    std::string message;
    while (running) {
        std::cout << "[You]: ";
        std::getline(std::cin, message);
        if (message == "exit") {
            running = false;
            break;
        }
        if (!message.empty()) {
            send(clientSocket, message.c_str(), message.size(), 0);
        }
    }

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}