#include "Server.h"

#include <iostream>
#include <thread>
#include <algorithm>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

Server::Server()
{
    serverSocket = -1;

    activeUsers = 0;
    totalMessages = 0;

    startTime =
        std::chrono::steady_clock::now();

    chatLog.open(
        "chat_history.txt",
        std::ios::app
    );
}

void Server::start()
{
    serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (serverSocket == -1)
    {
        std::cerr
            << "Socket creation failed\n";

        return;
    }

    int opt = 1;

    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt)
    );

    sockaddr_in serverAddress;

    serverAddress.sin_family =
        AF_INET;

    serverAddress.sin_port =
        htons(8080);

    serverAddress.sin_addr.s_addr =
        INADDR_ANY;

    if (
        bind(
            serverSocket,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) < 0)
    {
        std::cerr
            << "Bind failed\n";

        close(serverSocket);

        return;
    }

    if (
        listen(
            serverSocket,
            5
        ) < 0)
    {
        std::cerr
            << "Listen failed\n";

        close(serverSocket);

        return;
    }

    std::cout
        << "Server listening on port 8080...\n";

    while (true)
    {
        int clientSocket =
            accept(
                serverSocket,
                nullptr,
                nullptr
            );

        if (clientSocket < 0)
        {
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(
                clientsMutex
            );

            clientSockets.push_back(
                clientSocket
            );
        }

        std::thread clientThread(
            &Server::handleClient,
            this,
            clientSocket
        );

        clientThread.detach();
    }
}

void Server::broadcastMessage(
    const std::string& message,
    int senderSocket)
{
    std::lock_guard<std::mutex> lock(
        clientsMutex
    );

    for (int socket : clientSockets)
    {
        if (socket != senderSocket)
        {
            send(
                socket,
                message.c_str(),
                message.length(),
                0
            );
        }
    }
}
void Server::removeClient(
    int clientSocket,
    const std::string& username)
{
    std::lock_guard<std::mutex> lock(
        clientsMutex
    );

    // Remove from socket -> username map
    socketToUser.erase(
        clientSocket
    );

    // Remove from username -> socket map
    userToSocket.erase(
        username
    );

    // Remove socket from vector of clients
    clientSockets.erase(
        std::remove(
            clientSockets.begin(),
            clientSockets.end(),
            clientSocket
        ),
        clientSockets.end()
    );

    // Update statistics
    activeUsers--;

    std::cout
        << username
        << " disconnected.\n";
}
void Server::logMessage(
    const std::string& message)
{
    std::lock_guard<std::mutex> lock(
        clientsMutex
    );

    if (chatLog.is_open())
    {
        chatLog
            << message;

        chatLog.flush();
    }
}
void Server::sendUserList(
    int clientSocket)
{
    std::string userList =
        "Connected users:\n";

    {
        std::lock_guard<std::mutex> lock(
            clientsMutex
        );

        for (const auto& pair : userToSocket)
        {
            userList += pair.first;
            userList += "\n";
        }
    }

    send(
        clientSocket,
        userList.c_str(),
        userList.length(),
        0
    );
}
void Server::handlePrivateMessage(
    int senderSocket,
    const std::string& senderName,
    const std::string& message)
{
    size_t firstSpace =
        message.find(' ');

    if (firstSpace == std::string::npos)
    {
        return;
    }

    std::string targetUser =
        message.substr(
            1,
            firstSpace - 1
        );

    std::string privateMessage =
        message.substr(
            firstSpace + 1
        );

    int targetSocket = -1;

    {
        std::lock_guard<std::mutex> lock(
            clientsMutex
        );

        auto it =
            userToSocket.find(
                targetUser
            );

        if (it != userToSocket.end())
        {
            targetSocket =
                it->second;
        }
    }

    if (targetSocket == -1)
    {
        std::string errorMessage =
            "User not found.\n";

        send(
            senderSocket,
            errorMessage.c_str(),
            errorMessage.length(),
            0
        );

        return;
    }

    std::string formattedMessage =
        "[Private] "
        + senderName
        + ": "
        + privateMessage
        + "\n";

    send(
        targetSocket,
        formattedMessage.c_str(),
        formattedMessage.length(),
        0
    );
    logMessage(
        formattedMessage
    );
    std::cout
        << "Private message from "
        << senderName
        << " to "
        << targetUser
        << std::endl;
}
void Server::broadcastToRoom(
    const std::string& message,
    int senderSocket)
{
    if (!clientRooms.count(senderSocket))
    {
        broadcastMessage(
            message,
            senderSocket
        );

        return;
    }

    std::lock_guard<std::mutex> lock(
        clientsMutex
    );

    std::string roomName =
        clientRooms[senderSocket];

    for (int socket : rooms[roomName])
    {
        if (socket != senderSocket)
        {
            send(
                socket,
                message.c_str(),
                message.length(),
                0
            );
        }
    }
}
void Server::sendStatistics(
    int clientSocket)
{
    auto currentTime =
        std::chrono::steady_clock::now();

    auto uptimeSeconds =
        std::chrono::duration_cast<
            std::chrono::seconds>(
            currentTime - startTime
        ).count();

    std::string statsMessage =
        "Server Statistics\n\n";

    statsMessage +=
        "Active users: "
        + std::to_string(
            activeUsers.load())
        + "\n";

    statsMessage +=
        "Messages sent: "
        + std::to_string(
            totalMessages.load())
        + "\n";

    statsMessage +=
        "Uptime: "
        + std::to_string(
            uptimeSeconds)
        + " seconds\n";

    send(
        clientSocket,
        statsMessage.c_str(),
        statsMessage.length(),
        0
    );
}
void Server::joinRoom(
    int clientSocket,
    const std::string& roomName)
{
    std::lock_guard<std::mutex> lock(
        clientsMutex
    );

    // leave old room first
    if (clientRooms.count(clientSocket))
    {
        std::string oldRoom =
            clientRooms[clientSocket];

        auto& members =
            rooms[oldRoom];

        members.erase(
            std::remove(
                members.begin(),
                members.end(),
                clientSocket
            ),
            members.end()
        );
    }

    rooms[roomName].push_back(
        clientSocket
    );

    clientRooms[clientSocket] =
        roomName;
}
void Server::leaveRoom(
    int clientSocket)
{
    std::lock_guard<std::mutex> lock(
        clientsMutex
    );

    if (!clientRooms.count(clientSocket))
    {
        return;
    }

    std::string roomName =
        clientRooms[clientSocket];

    auto& members =
        rooms[roomName];

    members.erase(
        std::remove(
            members.begin(),
            members.end(),
            clientSocket
        ),
        members.end()
    );

    clientRooms.erase(
        clientSocket
    );
}
void Server::handleClient(
    int clientSocket)
{
    char buffer[1024];

    int bytesReceived =
        recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

    if (bytesReceived <= 0)
    {
        close(clientSocket);
        return;
    }

    std::string username(
        buffer,
        bytesReceived
    );

    while (
        !username.empty()
        &&
        (
            username.back() == '\n'
            ||
            username.back() == '\r'
        )
    )
    {
        username.pop_back();
    }

    {
        std::lock_guard<std::mutex> lock(
            clientsMutex
        );

        socketToUser[clientSocket] =
            username;

        userToSocket[username] =
            clientSocket;
    }

    activeUsers++;

    std::cout
        << username
        << " joined the chat.\n";

    std::string joinMessage =
        username
        + " joined the chat.\n";

    broadcastMessage(
        joinMessage,
        clientSocket
    );

    logMessage(
        joinMessage
    );

    while (true)
    {
        bytesReceived =
            recv(
                clientSocket,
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

        while (
            !message.empty()
            &&
            (
                message.back() == '\n'
                ||
                message.back() == '\r'
            )
        )
        {
            message.pop_back();
        }

        // /quit
        if (message == "/quit")
        {
            std::string leaveMessage =
                username
                + " left the chat.\n";

            broadcastMessage(
                leaveMessage,
                clientSocket
            );

            logMessage(
                leaveMessage
            );

            break;
        }

        // /users
        else if (message == "/users")
        {
            sendUserList(
                clientSocket
            );
        }

        // /stats
        else if (message == "/stats")
        {
            sendStatistics(
                clientSocket
            );
        }
        else if (message.rfind("/join ", 0) == 0)
        {
            std::string roomName =
                message.substr(6);

            joinRoom(
                clientSocket,
                roomName
            );

            std::string response =
                "Joined room "
                + roomName
                + "\n";

            send(
                clientSocket,
                response.c_str(),
                response.length(),
                0
            );
        }
        else if (message == "/leave")
        {
            leaveRoom(
                clientSocket
            );

            std::string response =
                "Left current room\n";

            send(
                clientSocket,
                response.c_str(),
                response.length(),
                0
            );
        }
        // private message
        else if (
            !message.empty()
            &&
            message[0] == '@'
        )
        {
            handlePrivateMessage(
                clientSocket,
                username,
                message
            );

            totalMessages++;
        }

        // public message
        else
        {
            std::string finalMessage =
                username
                + ": "
                + message
                + "\n";

            std::cout
                << finalMessage;

            broadcastMessage(
            finalMessage,
            clientSocket
        );

            logMessage(
                finalMessage
            );

            totalMessages++;
        }
    }

    removeClient(
        clientSocket,
        username
    );

    close(
        clientSocket
    );
}
int main()
{
    Server server;

    server.start();

    return 0;
}