#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <Windows.h>
#include <thread>
#include <mutex>
#include <list>
#include <fmt/core.h>
#include "DataBase.h"

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080

std::mutex coutMutex;
std::list<SOCKET> clients;

void HandleThread(SOCKET clientSocket) {
    std::string username;
    std::string password;
    std::string userInfo;
    char buffer[4096];
    int bytesReceived = 0;

    bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived <= 0) {
        clients.remove(clientSocket);
        closesocket(clientSocket);
        return;
    }
    buffer[bytesReceived] = '\0';
    userInfo = buffer;
    size_t pos = userInfo.find(":");
    username = userInfo.substr(0, pos);
    password = (pos == std::string::npos) ? "" : userInfo.substr(pos + 1);

    std::string response;
    int result = checkAuth(username, password, response);
    if (result != 0) {
        fmt::print(stderr, "Не удалось зарегистрировать пользователя: {}\n", username);
    }

    result = send(clientSocket, response.c_str(), (int)response.size(), 0);
    if (result == SOCKET_ERROR) {
        fmt::print(stderr, "Failed send response\n");
    }

    if (bytesReceived > 0) {
        std::lock_guard<std::mutex> lock(coutMutex);
        fmt::print("Клиент: {} подключился\n", username);
    }

    do {
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            std::lock_guard<std::mutex> lock(coutMutex);
            fmt::print("[{}]: {}\n", username, buffer);
            // Отправка ответа
            std::string response = "Получен ответ от сервера: ";
            response += "[" + username + "]" + buffer;
            for (auto client : clients) {
                if (client == clientSocket) {
                    continue;
                }
                int sendResult = send(client, buffer, (int)response.size(), 0);
                if (sendResult == SOCKET_ERROR) {
                    fmt::print("Send failed {}\n", WSAGetLastError());
                }
            }
        }
        else if (bytesReceived == 0) {
            std::lock_guard<std::mutex> lock(coutMutex);
            fmt::print("Клиент отключился\n");
            clients.remove(clientSocket);
            closesocket(clientSocket);
        }
        else {
            std::lock_guard<std::mutex> lock(coutMutex);
            fmt::print("Клиент отключился\n");
            clients.remove(clientSocket);
            closesocket(clientSocket);
        }
    } while (bytesReceived > 0);
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // Инициализация Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fmt::print(stderr, "WSAStartup failed\n");
        return 1;
    }

    // Создание сокета
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        fmt::print(stderr, "Socket creation failed\n");
        WSACleanup();
        return 1;
    }

    // Настройка адреса
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;  // Слушаем на всех интерфейсах
    serverAddr.sin_port = htons(PORT);

    // Привязка сокета
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        fmt::print(stderr, "Bind failed\n");
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Прослушивание
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        fmt::print(stderr, "Listen failed\n");
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int result = openDB();
    if (result != 0) {
        fmt::print(stderr, "Create data base \n");
        return 0;
    }

    result = createTable();
    if (result != 0) {
        fmt::print(stderr, "Create createTable \n");
        return 0;
    }

    fmt::print("Server is listening on port {}\n", PORT);

    while (true) {
        SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket == INVALID_SOCKET) {
            fmt::print(stderr, "Accept failed\n");
            continue;
        }

        clients.push_back(clientSocket);

        std::thread clientThread(HandleThread, clientSocket);
        clientThread.detach();
    }

    WSACleanup();

    fmt::print("Server closed.\n");
    return 0;
}
