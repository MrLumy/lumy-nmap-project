#include "platform.h" // sockets for Windows or Linux (must be included first)
#include <iostream>   // std::cout, std::cin
#include <sstream>    // std::stringstream: cut a line into words
#include <string>     // std::string
#include <vector>     // std::vector: list of words / list of open ports
#include <cctype>     // std::isdigit
#include <cstdlib>    // std::exit

const int TIMEOUT_MS = 300;

bool isNumber(const std::string &text)
{
    if (text.empty())
        return false;   // empty text is not a number
    for (char c : text) // loop over every character
    {
        if (static_cast<int>(c) < 0 || !std::isdigit(c))
            return false;
    }
    return true;
}

bool validateIP(const std::string &ip)
{
    std::stringstream ss(ip);
    std::string part;
    int count = 0;
    while (std::getline(ss, part, '.'))
    {
        count++;
        if (!isNumber(part) || part.size() > 3)
            return false;
        if (std::stoi(part) > 255)
            return false;
    }
    return count == 4 && ip.back() != '.';
}

std::string readLine(const std::string &question)
{
    std::cout << question;
    std::string line;

    bool gotInput = static_cast<bool>(std::getline(std::cin, line));

    if (!gotInput)
    {
        std::cout << "\nInput closed. Bye.\n";
        std::exit(0);
    }
    return line;
}

std::string askIP()
{
    while (true)
    {
        std::string ip = readLine("Target IP (or localhost): ");
        if (ip == "localhost")
            return "127.0.0.1";
        if (validateIP(ip))
            return ip;
        std::cout << " Invalid IP.\n";
    }
}

void askPorts(int &startPort, int &endPort)
{
    while (true)
    {
        std::string line = readLine("Port (Enter = all, 1 number = one port, 2 numbers = range): ");

        for (char &c : line)
        {
            if (c == '-' || c == ',')
                c = ' ';
        }

        std::stringstream ss(line);
        std::vector<std::string> words;
        std::string word;
        while (ss >> word)
            words.push_back(word);

        if (words.empty())
        {
            startPort = 1;
            endPort = 65535;
            return;
        }

        if (words.size() > 2)
        {
            std::cout << "  Type at most 2 numbers.\n";
            continue;
        }

        bool isFivedigits = true;
        int values[2] = {0, 0};
        for (size_t i = 0; i < words.size(); i++)
        {
            if (!isNumber(words[i]) || words[i].size() > 5)
            {
                isFivedigits = false;
                break;
            }
            values[i] = std::stoi(words[i]); // converting into integers
            if (values[i] < 1 || values[i] > 65535)
            {
                isFivedigits = false;
                break;
            }
        }
        if (!isFivedigits)
        {
            std::cout << "  Ports must be whole numbers from 1 to 65535.\n";
            continue;
        }

        startPort = values[0];
        endPort = (words.size() == 2) ? values[1] : values[0];

        if (startPort > endPort) // "80 20" would be an empty range
        {
            std::cout << "The first port must not be bigger than the second.\n";
            continue;
        }
        return;
    }
}

bool isPortOpen(const std::string &ip, int port)
{
    socket_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); // create a TCP socket
    if (s == INVALID_SOCK)
    {
        std::cout << "Socket is not created" << std::endl;
        return false;
    }

    setNonBlocking(s);

    sockaddr_in addr{};                                       // address to connect
    addr.sin_family = AF_INET;                                // type AF_INET = IPv4
    addr.sin_port = htons(static_cast<unsigned short>(port)); // port in network byte order
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);           // convert to binary IP

    int rc = connect(s, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)); // start the handshake
    int err = LAST_SOCK_ERROR();
    bool open = false;

    if (rc == 0) // connected immediately
    {
        open = true;
    }
    else if (err == WOULD_BLOCK_ERROR) // handshake started, not finished
    {
        fd_set writeSet, errorSet;
        FD_ZERO(&writeSet);
        FD_SET(s, &writeSet); // socket becomes writable for linux/macos
        FD_ZERO(&errorSet);
        FD_SET(s, &errorSet); // Windows reports refused connection in eroorset

        timeval tv;
        tv.tv_sec = TIMEOUT_MS / 1000;           // seconds
        tv.tv_usec = (TIMEOUT_MS % 1000) * 1000; // mseconds

        if (select(static_cast<int>(s) + 1, nullptr, &writeSet, &errorSet, &tv) > 0)
        {
            int soError = 0;
            socklen_t len = sizeof(soError);
            getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&soError), &len);
            open = (soError == 0);
        }
    }

    CLOSE_SOCKET(s);
    return open;
}

int main()
{
    if (!netInit()) // start the network library
    {
        std::cout << "Could not start the network library.\n";
        return 1;
    }

    std::cout << "NetScan - only scan systems you own or have permission to test!! Owner of the program doesn't care and take responsibility for your action. Please don't end up in a jail!\n\n";

    std::string ip = askIP();
    int startPort, endPort;
    askPorts(startPort, endPort);

    int total = endPort - startPort + 1;
    std::cout << "\nScanning " << ip << " ports " << startPort << "-" << endPort << " (" << total << (total == 1 ? " port" : " ports") << ")...\n";
    if (total > 1000)
        std::cout << "More than 1K port will take lot of time. Go scroll a bit!:)\n";

    int openCount = 0;
    for (int port = startPort; port <= endPort; port++)
    {
        if (isPortOpen(ip, port))
        {
            std::cout << "  Port " << port << " is OPEN\n";
            openCount++;
        }
        if (total > 1000 && port % 5000 == 0)
            std::cout << "  ... checked up to port " << port << "\n";
    }

    std::cout << "\nDone. Open ports found: " << openCount << "\n";
    netCleanup();
    return 0;
}
