#ifndef SERVER_H
#define SERVER_H

#include <string>
#include <vector>
#include <mutex>
#include <unordered_map>
#include <fstream>
#include <atomic>
#include <chrono>

class Server
{
private:

    int serverSocket;

    std::vector<int> clientSockets;

    // socket -> username
    std::unordered_map<int, std::string> socketToUser;

    // username -> socket
    std::unordered_map<std::string, int> userToSocket;

    std::mutex clientsMutex;

    std::ofstream chatLog;

    // Statistics
    std::atomic<int> activeUsers;
    std::atomic<int> totalMessages;

    std::chrono::steady_clock::time_point startTime;

    // room name -> list of sockets
    std::unordered_map<
        std::string,
        std::vector<int>
    > rooms;

    // socket -> room name
    std::unordered_map<
        int,
        std::string
    > clientRooms;
public:

    Server();

    void start();

private:

    void handleClient(
        int clientSocket);

    void broadcastMessage(
        const std::string& message,
        int senderSocket);

    void sendUserList(
        int clientSocket);

    void sendStatistics(
        int clientSocket);

    void handlePrivateMessage(
        int senderSocket,
        const std::string& senderName,
        const std::string& message);

    void removeClient(
        int clientSocket,
        const std::string& username);

    void logMessage(
        const std::string& message);
        void joinRoom(
    int clientSocket,
    const std::string& roomName);

    void leaveRoom(
        int clientSocket);

    void broadcastToRoom(
        const std::string& message,
        int senderSocket);
};

#endif