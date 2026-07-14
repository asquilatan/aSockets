#pragma once

#include <winsock2.h>
#include <functional>
#include <atomic>
#include <string>

namespace net {

// ConnectionHandler callback.
// Parameters: client socket, client IP, client port.
using ConnectionHandler = std::function<void(SOCKET client_socket, const std::string& client_ip, int client_port)>;

class TcpServer {
public:
    TcpServer(const std::string& host, int port, ConnectionHandler handler);
    ~TcpServer();

    // Starts the server (blocks calling thread in listen loop)
    bool start();

    // Stops the server and closes the listening socket
    void stop();

private:
    bool init_winsock();
    void listen_loop();

    std::string host_;
    int port_;
    ConnectionHandler connection_handler_;
    
    SOCKET listen_socket_;
    std::atomic<bool> is_running_;
};

} // namespace net
