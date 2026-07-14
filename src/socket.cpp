#include "socket.h"
#include <ws2tcpip.h>
#include <iostream>
#include <thread>

namespace net {

TcpServer::TcpServer(const std::string& host, int port, ConnectionHandler handler)
    : host_(host), port_(port), connection_handler_(handler),
      listen_socket_(INVALID_SOCKET), is_running_(false) {}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::init_winsock() {
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "[TcpServer] WSAStartup failed: " << result << "\n";
        return false;
    }
    return true;
}

bool TcpServer::start() {
    if (is_running_) return true;

    if (!init_winsock()) return false;

    // Create IPv4 TCP Listening Socket
    listen_socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket_ == INVALID_SOCKET) {
        std::cerr << "[TcpServer] Socket creation failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return false;
    }

    // Set SO_REUSEADDR option so we can bind to the port immediately on restart
    char optval = 1;
    setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    // Bind socket to the specified host IP and port
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_);
    inet_pton(AF_INET, host_.c_str(), &server_addr.sin_addr);

    if (bind(listen_socket_, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "[TcpServer] Bind failed: " << WSAGetLastError() << "\n";
        closesocket(listen_socket_);
        WSACleanup();
        return false;
    }

    // Start listening for client connections
    if (listen(listen_socket_, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "[TcpServer] Listen failed: " << WSAGetLastError() << "\n";
        closesocket(listen_socket_);
        WSACleanup();
        return false;
    }

    is_running_ = true;
    listen_loop();

    return true;
}

void TcpServer::stop() {
    if (!is_running_) return;

    is_running_ = false;

    if (listen_socket_ != INVALID_SOCKET) {
        closesocket(listen_socket_);
        listen_socket_ = INVALID_SOCKET;
    }

    WSACleanup();
    std::cout << "[TcpServer] Server stopped.\n";
}

void TcpServer::listen_loop() {
    while (is_running_) {
        sockaddr_in client_addr;
        int addr_len = sizeof(client_addr);
        
        SOCKET client_socket = accept(listen_socket_, (struct sockaddr*)&client_addr, &addr_len);
        if (client_socket == INVALID_SOCKET) {
            if (!is_running_) break;
            std::cerr << "[TcpServer] Accept failed: " << WSAGetLastError() << "\n";
            continue;
        }

        // Get Client Details (IP and Port)
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip_str, INET_ADDRSTRLEN);
        std::string client_ip(ip_str);
        int client_port = ntohs(client_addr.sin_port);

        // Spawn a detached worker thread to handle client
        std::thread([this, client_socket, client_ip, client_port]() {
            connection_handler_(client_socket, client_ip, client_port);
        }).detach();
    }
}

} // namespace net
