// ---------------------------------------------------------------------------
// file that knows whether we are on Windows or
// Linux/macOS. Every other file just uses the names defined here
// (socket_t, CLOSE_SOCKET, netInit, setNonBlocking ...), so the rest of the
// project is identical on both systems.
//
// On Windows the socket library is called "Winsock" (winsock2.h).
// On Linux/macOS sockets are part of the normal POSIX system headers.
// ---------------------------------------------------------------------------
#pragma once

#ifdef _WIN32  // this symbol is defined automatically by Windows compilers
    #define WIN32_LEAN_AND_MEAN      // skip rarely used Windows headers (avoids a Winsock conflict)
    #include <winsock2.h>            // socket(), connect(), select(), send(), recv() ...
    #include <ws2tcpip.h>            // inet_pton() and socklen_t
    #pragma comment(lib, "ws2_32.lib") // Visual Studio: link the Winsock library (g++ uses -lws2_32 instead)

    typedef SOCKET socket_t;                 // a socket handle is called SOCKET on Windows
    #define INVALID_SOCK INVALID_SOCKET      // value that means "socket() failed"
    #define CLOSE_SOCKET(s) closesocket(s)   // Windows closes sockets with closesocket()
    #define LAST_SOCK_ERROR() WSAGetLastError() // read the error code of the last socket call
    #define WOULD_BLOCK_ERROR WSAEWOULDBLOCK // "connect started but not finished yet"
    #define SEND_FLAGS 0                     // no special flags needed on Windows
#else
    #include <sys/types.h>
    #include <sys/socket.h>   // socket(), connect(), send(), recv()
    #include <netinet/in.h>   // sockaddr_in
    #include <arpa/inet.h>    // inet_pton(), htons()
    #include <sys/select.h>   // select(), fd_set
    #include <unistd.h>       // close()
    #include <fcntl.h>        // fcntl() to switch a socket to non-blocking mode
    #include <cerrno>         // errno = last error number

    typedef int socket_t;                    // a socket handle is just an int on Linux
    #define INVALID_SOCK (-1)                // socket() returns -1 on failure
    #define CLOSE_SOCKET(s) close(s)         // Linux closes sockets with close()
    #define LAST_SOCK_ERROR() errno          // error code of the last call
    #define WOULD_BLOCK_ERROR EINPROGRESS    // "connect started but not finished yet"
#endif

// netInit(): prepare the network library. Windows REQUIRES WSAStartup before any socket call.
inline bool netInit()
{
#ifdef _WIN32
    WSADATA wsa;                                  // Windows fills this with library info
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0; // ask for Winsock 2.2; 0 means success
#else
    return true;                                  // Linux needs no initialisation
#endif
}

// netCleanup(): release the network library when the program ends.
inline void netCleanup()
{
#ifdef _WIN32
    WSACleanup();   // matching call for WSAStartup
#endif
}
// IMPORTANT TO LEARN
// Non-blocking mode
inline bool setNonBlocking(socket_t s)
{
#ifdef _WIN32
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags == -1) return false;
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}
