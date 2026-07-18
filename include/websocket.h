#pragma once

#include <string>
#include <vector>
#include <cstdint>

#if defined(_WIN32)
#include <winsock2.h>
#else
using SOCKET = int;
#endif

namespace crypto {
    std::vector<uint8_t> sha1(const std::string& input);
    std::string base64_encode(const std::vector<uint8_t>& data);
} // namespace crypto

namespace websocket {
    std::string calculate_accept_key(const std::string& client_key);
} // namespace websocket
