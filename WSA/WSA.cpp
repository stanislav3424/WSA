#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

void init_winsock()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        std::cerr << "WSAStartup failed" << std::endl;
        exit(1);
    }
}

void cleanup_winsock() { WSACleanup(); }

#ifdef SERVER

void handle_client(SOCKET clientSock, sockaddr_in clientAddr)
{
    char clientIp[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &clientAddr.sin_addr, clientIp, sizeof(clientIp));
    std::cout << "The client is connected: " << clientIp << ":" << ntohs(clientAddr.sin_port) << std::endl;

    char buffer[1024]{};
    int bytesReceived = recv(clientSock, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0)
    {
        std::cout << "Received: " << buffer << std::endl;
        std::string response = std::string("The server received: ") + buffer;
        send(clientSock, response.c_str(), static_cast<int>(response.size()), 0);
    }

    closesocket(clientSock);
    std::cout << "The client is disconnected: " << clientIp << std::endl;
}

void run_server()
{
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed" << std::endl;
        return;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(5000);

    if (bind(listenSock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
    {
        std::cerr << "Bind failed" << std::endl;
        closesocket(listenSock);
        return;
    }

    if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR)
    {
        std::cerr << "Listen failed" << std::endl;
        closesocket(listenSock);
        return;
    }

    std::cout << "The server is running" << std::endl;

    while (true)
    {
        sockaddr_in clientAddr{};
        int clientSize = sizeof(clientAddr);
        SOCKET clientSock = accept(listenSock, (sockaddr*)&clientAddr, &clientSize);
        if (clientSock == INVALID_SOCKET)
        {
            std::cerr << "Accept failed" << std::endl;
            continue;
        }
        std::thread(handle_client, clientSock, clientAddr).detach();
    }

    closesocket(listenSock);
}

#endif // SERVER

#ifdef CLIENT

void run_client()
{
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed\n";
        return;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5000);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
    {
        std::cerr << "Connect failed" << std::endl;
        closesocket(sock);
        return;
    }

    std::string msg = "Hello from client!";
    send(sock, msg.c_str(), static_cast<int>(msg.size()), 0);

    char buffer[1024]{};
    int bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0)
    {
        std::cout << "Server response: " << buffer << std::endl;
    }

    closesocket(sock);
}

#endif // CLIENT

int main()
{
    init_winsock();

#ifdef SERVER
    run_server();
#elif defined(CLIENT)
    run_client();
#endif

    cleanup_winsock();
    return 0;
}
