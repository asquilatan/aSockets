#include "socket.h"
#include "handler.h"
#include "websocket.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <cctype>

// Helper to read incoming HTTP request bytes until headers are fully loaded.
// It reads from the socket and appends to a string until it detects the end-of-header delimiter.
std::string read_http_request(SOCKET client_socket) {
    std::string request;
    char buffer[1024];
    int bytes_received;

    while (true) {
        bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0) break; // Connection closed or error

        buffer[bytes_received] = '\0';
        request.append(buffer, bytes_received);

        // Detect end of HTTP headers (CRLF+CRLF or LF+LF)
        if (request.find("\r\n\r\n") != std::string::npos || request.find("\n\n") != std::string::npos) {
            break;
        }
    }
    return request;
}

int main() {
    http::HttpHandler http_handler;

    // Register test routes
    http_handler.register_route("GET", "/", [](const http::HttpRequest& req) {
        http::HttpResponse res;
        res.status_code = 200;
        res.status_text = "OK";
        res.headers["Content-Type"] = "text/html";
        res.body = "<h1>Hello from aSockets C++ TCP Server!</h1>";
        return res;
    });

    http_handler.register_route("POST", "/login", [](const http::HttpRequest& req) {
        http::HttpResponse res;
        if (req.body.find("secret123") != std::string::npos) {
            res.status_code = 200;
            res.status_text = "OK";
            res.headers["Content-Type"] = "application/json";
            res.body = "{\"status\":\"success\"}";
        } else {
            res.status_code = 401;
            res.status_text = "Unauthorized";
            res.headers["Content-Type"] = "text/plain";
            res.body = "Invalid credentials";
        }
        return res;
    });

    // Register /ws as a valid WebSocket endpoint route
    http_handler.register_route("GET", "/ws", [](const http::HttpRequest& req) {
        // Dummy handler; upgrades are intercepted and processed inside HttpHandler
        http::HttpResponse res;
        return res;
    });

    // Connection Handler callback linking raw socket reads/writes to HTTP Handler
    auto on_connection = [&http_handler](SOCKET client_socket, const std::string& ip, int port) {
        std::cout << "[Server] Connection received from " << ip << ":" << port << "\n";
        
        std::string raw_request = read_http_request(client_socket);
        if (raw_request.empty()) {
            std::cout << "[Server] Empty request received. Closing connection.\n";
            closesocket(client_socket);
            return;
        }

        // Process request using the HTTP Handler
        std::string raw_response = http_handler.handle_request(raw_request);

        // Send the response (whether standard HTTP or 101 Switch Protocols)
        send(client_socket, raw_response.c_str(), static_cast<int>(raw_response.size()), 0);

        // Check if the response was a WebSocket Switch Protocols handshake (status 101)
        if (raw_response.rfind("HTTP/1.1 101", 0) == 0) {
            std::cout << "[Server] Upgraded connection to WebSocket for " << ip << ":" << port << "\n";
            
            // Temporary for testing handshake in Step 1: close socket immediately after handshake
            closesocket(client_socket);
            std::cout << "[Server] Handshake test: Closed WebSocket connection for " << ip << ":" << port << "\n";
        } else {
            closesocket(client_socket);
            std::cout << "[Server] Handled request and closed connection for " << ip << ":" << port << "\n";
        }
    };

    net::TcpServer server("127.0.0.1", 8080, on_connection);
    std::cout << "[Server] Starting TCP Server on 127.0.0.1:8080...\n";
    std::cout << "[Server] Press Ctrl+C in this console to stop.\n";

    if (!server.start()) {
        std::cerr << "[Server] Failed to initialize server.\n";
        return 1;
    }

    return 0;
}
