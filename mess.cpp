#pragma comment (lib,"ws2_32.lib")
#include <iostream>
#include <WinSock2.h>
#include <string>

#define PORT 8080

int main()
{
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	setlocale(LC_ALL, "RU");
	WSADATA wsaData;
	int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (result != 0) {
		std::cout << "Winsock Failed: " << result << std::endl;
		return 1;
	}

	SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (listenSocket == INVALID_SOCKET) {
		std::cout << "create socket failed: " << WSAGetLastError() << std::endl;
		return 1;
	}

	sockaddr_in serverInfo;
	serverInfo.sin_family = AF_INET;
	serverInfo.sin_port = htons(PORT);
	serverInfo.sin_addr.s_addr = INADDR_ANY;

	result = bind(listenSocket, (sockaddr*)&serverInfo, sizeof(serverInfo));
	if (result == SOCKET_ERROR) {
		std::cout << "bind failed: " << result << std::endl;
		closesocket(listenSocket);
		return 1;
	}

	result = listen(listenSocket, SOMAXCONN);
	if (result == SOCKET_ERROR) {
		std::cout << "listen failed:  " << WSAGetLastError() << std::endl;
		closesocket(listenSocket);
		return 1;
	}

	std::cout << "Сервер запущен, ожидание подключение к порту : " << PORT << std::endl;

	//останавливаем работу программы до момента пока не отключится клиент
	SOCKET clientSocket = accept(listenSocket, NULL, NULL);
	if (clientSocket == INVALID_SOCKET) {
		std::cout << "accept failed:  " << WSAGetLastError() << std::endl;
		closesocket(listenSocket);
		return 1;
	}

	std::cout << "Клиент подключился " << std::endl;

	closesocket(listenSocket);

	char messageBuffer[512];
	int bytesReceived;

	do {
		bytesReceived = recv(clientSocket, messageBuffer, sizeof(messageBuffer), 0 );
		if (bytesReceived > 0) {
			messageBuffer[bytesReceived] = '\0';
			std::cout << " Получено от клиента : " << messageBuffer << std::endl;

		}
	} while (bytesReceived > 0);

	



}

