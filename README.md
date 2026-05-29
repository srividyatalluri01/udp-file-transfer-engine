**UDP File Transfer Engine**

A simple UDP-based client/server that transfers lines from multiple small files on the client to the server, the server concatenates and sorts them, and then sends the sorted result back to the client.

**Prerequisites**:
- **OS**: macOS or Linux (POSIX sockets).
- **Compiler**: `g++` with C++11 support.
- **Ports**: UDP port `7777` must be available.

**Repository layout**:
- [client/client.cpp](client/client.cpp) — client implementation.
- [server/server.cpp](server/server.cpp) — server implementation.

**Build**

compile with `g++` (quick):

```bash
g++ -std=c++11 -o server/server server/server.cpp
g++ -std=c++11 -o client/client client/client.cpp

```

**Run**
1. Start the server (in one terminal):

```bash
./server/server
```

2. Start the client (in another terminal):

```bash
./client/client
```

The client will prompt: `Enter the IP address of the server:`. If you run both programs locally, enter `127.0.0.1`.

**What happens**
- The client reads small files `file1.txt`…`file10.txt` from the `client/` directory and sends batches of lines to the server using UDP.
- The server collects received messages, writes `concatenated_file.txt`, parses and sorts the lines and writes `sorted_file.txt`, then sends the sorted file back to the client.
- The client saves the incoming concatenated/sorted content to `received_file.txt`.

**Outputs**
- Server: `concatenated_file.txt`, `sorted_file.txt` (in `server/` working directory).
- Client: `received_file.txt` (in `client/` working directory).


**Notes**
- The programs were implemented for educational/testing purposes; they expect files `file1.txt`…`file10.txt` to exist in the `client/` directory.

