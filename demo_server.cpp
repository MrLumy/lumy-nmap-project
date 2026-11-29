//Simple server that listens to port 5555 in ip 127.0.0.1 for demo
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>

using namespace std;

int main()
{
  SOCKET serverSocket, acceptSocket;
  int port = 5555;
  WSADATA wsaData;
  int wsaerr;
  WORD wVersionRequested = MAKEWORD(2, 2);
  wsaerr = WSAStartup(wVersionRequested, &wsaData);
  if (wsaerr != 0)
  {
    cout << "Error" << endl;
    return -1; // without Winsock nothing else can work
  }
  else
  {
    cout << "Status: " << wsaData.szSystemStatus << endl;
  }

  serverSocket = INVALID_SOCKET;
  serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (serverSocket == INVALID_SOCKET)
  {
    cout << "GGs" << WSAGetLastError() << endl; // () added: call the function to get the error number
    WSACleanup();
    return -1;
  }
  else
  {
    cout << "socket() is doing great" << endl;
  }
  sockaddr_in service{}; // {} sets every field to zero
  service.sin_family = AF_INET;
  inet_pton(AF_INET, "127.0.0.1", &service.sin_addr.s_addr);
  service.sin_port = htons(port);
  if (bind(serverSocket, (SOCKADDR *)&service, sizeof(service)) == SOCKET_ERROR)
  {
    cout << "bind() error: " << WSAGetLastError() << endl;
    WSACleanup();
    return -1;
  }
  else
  {
    cout << "bind() is doing great" << endl;
  }
  if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) // SOMAXCONN = biggest waiting line allowed (was 1)
  {
    cout << "listen() error: " << WSAGetLastError() << endl;
    WSACleanup();
    return -1;
  }
  else
  {
    cout << "listen() is doing great" << endl;
  }

  int clients = 0;
  while (true)
  {
    acceptSocket = accept(serverSocket, NULL, NULL);
    if (acceptSocket == INVALID_SOCKET)
    {
      cout << "accept() error: " << WSAGetLastError() << endl;
      break;
    }
    clients++;
    cout << "Client #" << clients << " connected" << endl;
    closesocket(acceptSocket);
  }
  closesocket(serverSocket);
  WSACleanup();
  return 0;
}