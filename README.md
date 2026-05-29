**UDP File Transfer Engine**

## 📌 Project Requirements

- A **server process (data server)** listens on UDP port **7777** and waits for incoming UDP data segments.
- A **client process** starts execution and connects to the server using a manually provided or stored IP address.
- The client transfers data from **ten files** to the server:
  - Random file selection from available files.
  - Random transmission of **1–3 lines starting from line #1 or later**.
  - Each line is transmitted using a **separate `sendto()` call**.
- The client must include enough information for reconstruction:
  - File name
  - Line number
  - Total lines per file (as required for reconstruction)
- UDP may cause:
  - Packet loss
  - Out-of-order delivery
  - Duplicate packets  
  → The system must handle these cases appropriately.
- After receiving all data:
  - The server reconstructs the original files.
  - Concatenates all files into a single file.
  - Sends the final processed file back to the client in correct order.
 
## 📌 Solution Implemented 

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

