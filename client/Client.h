#ifndef CLIENT_H
#define CLIENT_H

class Client
{
private:

    int socketFd;

public:

    Client();

    void connectToServer();

    void receiveMessages();

    void start();
};

#endif