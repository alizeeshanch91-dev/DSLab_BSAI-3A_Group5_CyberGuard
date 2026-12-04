#include <iostream>
#include <sstream>
#include <string>
#include <cctype>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    #define closeSocket closesocket
    #define SEND_FLAGS 0
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    typedef int SOCKET;
    #define INVALID_SOCKET (-1)
    #define closeSocket close
    #define SEND_FLAGS MSG_NOSIGNAL
#endif

#include "Server.h"
#include "Api.h"
using namespace std;

static string statusText(int status) {
    if (status == 200) {
        return "OK";
    }
    else if (status == 403) {
        return "Forbidden";
    }
    else if (status == 404) {
        return "Not Found";
    }
    else {
        return "Method Not Allowed";
    }
}

static void sendAll(SOCKET client, string data) {
    int sent = 0;
    int total = (int)data.length();
    while (sent < total) {
        int n = send(client, data.c_str() + sent, total - sent, SEND_FLAGS);
        if (n <= 0) {
            return;
        }
        sent += n;
    }
}

static void handleClient(SOCKET client) {
    // do not wait forever if the browser opens a connection and says nothing
#ifdef _WIN32
    DWORD ms = 400;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof(ms));
#else
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 400000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif

    string request = "";
    char buffer[2048];
    while (request.find("\r\n\r\n") == string::npos && request.length() < 8000) {
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) {
            return;
        }
        request.append(buffer, n);
    }

    // first line looks like: GET /api/state HTTP/1.1
    istringstream firstLine(request);
    string method, target, version;
    firstLine >> method >> target >> version;

    string path = target;
    string query = "";
    size_t mark = target.find('?');
    if (mark != string::npos) {
        path = target.substr(0, mark);
        query = target.substr(mark + 1);
    }

    string lower = request;
    for (size_t i = 0; i < lower.length(); i++) {
        lower[i] = tolower((unsigned char)lower[i]);
    }
    bool hasToken = lower.find("x-cyberguard:") != string::npos;

    int status;
    string contentType;
    string body = handleRequest(method, path, query, hasToken, status, contentType);

    string header = "HTTP/1.1 " + to_string(status) + " " + statusText(status) + "\r\n";
    header += "Content-Type: " + contentType + "\r\n";
    header += "Content-Length: " + to_string(body.length()) + "\r\n";
    header += "Cache-Control: no-store\r\n";
    header += "Connection: close\r\n\r\n";

    sendAll(client, header);
    sendAll(client, body);

    if (path.substr(0, 5) == "/api/") {
        cout << "  " << method << " " << path << " -> " << status << endl;
    }
}

void runServer(int port) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        cout << "Could not create the socket." << endl;
        return;
    }

#ifndef _WIN32
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif

    // only this computer can connect (127.0.0.1)
    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);

    if (::bind(server, (sockaddr*)&address, sizeof(address)) != 0) {
        cout << "Port " << port << " is already in use. Close the other CyberGuard window first." << endl;
        return;
    }
    listen(server, 10);

    cout << "CyberGuard is running." << endl;
    cout << "Open this in your browser:  http://localhost:" << port << endl;
    cout << "Press Ctrl+C here to stop." << endl << endl;

    while (true) {
        SOCKET client = accept(server, NULL, NULL);
        if (client == INVALID_SOCKET) {
            continue;
        }
        handleClient(client);
        closeSocket(client);
    }
}
