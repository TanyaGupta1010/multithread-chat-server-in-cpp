# Multithreaded Chat Server in C++

A multithreaded TCP chat application built in C++17 using POSIX sockets. The server supports multiple concurrent clients, private messaging, chat rooms, server statistics, persistent logging, and thread-safe synchronization.

---

## Features

### Multi-client support

* Multiple clients can connect simultaneously.
* Each client is handled using a separate thread.

### Public chat

* Messages are broadcast to other connected clients.

### Usernames

* Users choose a username when connecting.
* Username-to-socket and socket-to-username mappings are maintained using `std::unordered_map`.

### Private messaging

Send messages to a specific user:

```text
@username message
```

Example:

```text
@sonu hello!
```

Only the target user receives the message.

### List active users

```text
/users
```

Displays all currently connected users.

### Server statistics

```text
/stats
```

Displays:

* Active users
* Total messages sent
* Server uptime

Statistics are maintained using `std::atomic`.

### Graceful disconnect

```text
/quit
```

Safely removes the client and closes the connection.

### Chat history logging

All chat activity is saved to:

```text
chat_history.txt
```

using `std::ofstream`.

### Chat rooms

Users can join a room:

```text
/join room1
```

Leave the current room:

```text
/leave
```

#### Room architecture

```text
room1
------
Tanya
Sonu

room2
------
Pinky
Raj
```

If Tanya sends:

```text
hello
```

only Sonu receives the message.

Users that are not part of any room fall back to normal global broadcasting.

Example:

```text
room1
------
Tanya
Sonu

No room
-------
Pinky
```

If Tanya sends:

```text
hello room1
```

only Sonu receives it.

If Pinky sends:

```text
hello everyone
```

all users outside rooms receive the message.

---

## Technologies Used

* C++17
* POSIX Sockets
* CMake
* std::thread
* std::mutex
* std::lock_guard
* std::atomic
* std::vector
* std::unordered_map
* fstream

---

## Networking Concepts Used

* TCP
* Client-server architecture
* IP addresses
* Ports
* socket()
* bind()
* listen()
* accept()
* send()
* recv()
* close()

---

## Concurrency Concepts Used

* std::thread
* detach()
* join()
* Mutexes
* Race conditions
* Critical sections
* Deadlocks
* Thread safety

---

## Project Structure

```text
multithread-chat-server/

server/
│
├── Server.h
└── Server.cpp

client/
│
├── Client.h
└── Client.cpp

common/
│
└── Message.h

CMakeLists.txt
README.md
chat_history.txt
```

---

## Build Instructions

Create build directory:

```bash
mkdir build
cd build
```

Generate build files:

```bash
cmake ..
```

Compile:

```bash
make
```

---

## Run

Start the server:

```bash
./server
```

Start clients:

```bash
./client
```

---

## System Architecture

```text
                     Server
                         |
          --------------------------------
          |              |               |
       Client1        Client2         Client3
          |              |               |
      Thread 1        Thread 2        Thread 3
```

Each client connection is handled by a dedicated thread.

---

## Design Choices

### Thread-per-client model

Each connected client is serviced by an independent thread.

Advantages:

* Simple design
* Easy to understand
* Good for moderate numbers of clients

Limitation:

* Not ideal for thousands of simultaneous clients

Possible improvements:

* Thread pool
* epoll
* Event-driven architecture

---

## Concepts Learned

### Networking

* TCP sockets
* Client-server communication
* Socket API

### Multithreading

* std::thread
* detach()
* join()

### Synchronization

* std::mutex
* std::lock_guard
* std::atomic
* Deadlock debugging

### Modern C++

* Classes
* Encapsulation
* References
* Vectors
* Unordered maps

### System Design

* Broadcast architecture
* Room-based messaging
* Thread-per-client scalability
* Concurrent access protection

---

## Resume Description

Built a multithreaded TCP chat application in C++17 using POSIX sockets and thread-safe synchronization primitives. Implemented concurrent client handling, private messaging, room-based communication, persistent logging, server statistics, and a custom client application using `std::thread`.
