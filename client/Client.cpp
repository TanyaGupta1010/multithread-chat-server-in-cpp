#include "Client.h"

#include <iostream>
#include <string>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <string>
#include <sys/socket.h>

Client::Client()
{
    socketFd = -1;
}

void Client::connectToServer()
{
    socketFd = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (socketFd == -1)
    {
        std::cerr
            << "Socket creation failed\n";

        return;
    }

    sockaddr_in serverAddress;

    serverAddress.sin_family =
        AF_INET;

    serverAddress.sin_port =
        htons(8080);

    serverAddress.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    if (
        connect(
            socketFd,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) < 0
    )
    {
        std::cerr
            << "Connection failed\n";

        close(socketFd);

        return;
    }

    std::cout
        << "Connected to server.\n";
}

void Client::receiveMessages()
{
    char buffer[1024];

    while (true)
    {
        int bytesReceived =
            recv(
                socketFd,
                buffer,
                sizeof(buffer),
                0
            );

        if (bytesReceived <= 0)
        {
            break;
        }

        std::string message(
            buffer,
            bytesReceived
        );

        std::cout
            << message;
    }
}

void Client::start()
{
    connectToServer();

    std::string username;

    std::cout
        << "Enter username: ";

    std::getline(
        std::cin,
        username
    );

    send(
        socketFd,
        username.c_str(),
        username.length(),
        0
    );

    std::thread receiverThread(
        &Client::receiveMessages,
        this
    );

    while (true)
    {
        std::string message;

        std::getline(
            std::cin,
            message
        );

        send(
            socketFd,
            message.c_str(),
            message.length(),
            0
        );

        if (message == "/quit")
        {
            break;
        }
    }

    receiverThread.join();

    close(
        socketFd
    );
}
int main()
{
    Client client;

    client.start();

    return 0;
}