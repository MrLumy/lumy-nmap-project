# NetScan (C++ Cross-Platform TCP Port Scanner)

A lightweight TCP connect port scanner written in C++ using Winsock2 on Windows and POSIX sockets on Linux/macOS.

## Build
**Windows (g++):**
`g++ main.cpp -o netscan.exe -lws2_32`

**Linux / macOS:**
`g++ main.cpp -o netscan`