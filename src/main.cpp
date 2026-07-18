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

    // Connection Handler callback linking raw socket reads/writes to HTTP Handler
    auto on_connection = [&http_handler](SOCKET client_socket, const std::string& ip, int port) {
        std::cout << "[Server] Connection received from " << ip << ":" << port << "\n";
        
        std::string raw_request = read_http_request(client_socket);
        if (raw_request.empty()) {
            std::cout << "[Server] Empty request received. Closing connection.\n";
            closesocket(client_socket);
            return;
        }

        // Helper lambda to search case-insensitive headers in the raw request
        auto get_header_value = [](const std::string& raw, const std::string& header_name) {
            std::string name = header_name + ":";
            auto it = std::search(
                raw.begin(), raw.end(),
                name.begin(), name.end(),
                [](char ch1, char ch2) { return std::tolower(ch1) == std::tolower(ch2); }
            );
            if (it == raw.end()) return std::string("");
            
            auto val_start = it + name.size();
            auto line_end = std::find(val_start, raw.end(), '\r');
            if (line_end == raw.end()) {
                line_end = std::find(val_start, raw.end(), '\n');
            }
            
            while (val_start < line_end && std::isspace(static_cast<unsigned char>(*val_start))) {
                val_start++;
            }
            auto val_end = line_end;
            while (val_end > val_start && std::isspace(static_cast<unsigned char>(*(val_end - 1)))) {
                val_end--;
            }
            return std::string(val_start, val_end);
        };

        // Detect WebSocket Upgrade request
        std::string upgrade_hdr = get_header_value(raw_request, "Upgrade");
        std::string ws_key = get_header_value(raw_request, "Sec-WebSocket-Key");

        if (upgrade_hdr == "websocket" && !ws_key.empty()) {
            std::string accept_key = websocket::calculate_accept_key(ws_key);
            
            // Build and send the 101 Switching Protocols response
            std::string handshake = 
                "HTTP/1.1 101 Switching Protocols\r\n"
                "Upgrade: websocket\r\n"
                "Connection: Upgrade\r\n"
                "Sec-WebSocket-Accept: " + accept_key + "\r\n\r\n";
            
            send(client_socket, handshake.c_str(), static_cast<int>(handshake.size()), 0);
            std::cout << "[Server] Upgraded connection to WebSocket for " << ip << ":" << port << "\n";
            
            // Temporary for testing handshake in Step 1: close socket immediately after handshake
            closesocket(client_socket);
            std::cout << "[Server] Handshake test: Closed WebSocket connection for " << ip << ":" << port << "\n";
        } else {
            // Process regular HTTP requests using the HTTP Handler
            std::string raw_response = http_handler.handle_request(raw_request);
            send(client_socket, raw_response.c_str(), static_cast<int>(raw_response.size()), 0);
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
