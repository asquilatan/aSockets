#include "handler.h"
#include <iostream>
#include <cassert>

// Test class helper exposing private parser for testing
class HttpHandlerTestHelper : public http::HttpHandler {
public:
    http::HttpRequest test_parse(const std::string& raw) {
        return parse_request(raw);
    }
};

void test_parsing_crlf() {
    HttpHandlerTestHelper helper;
    std::string raw = 
        "POST /login HTTP/1.1\r\n"
        "Host: www.example.com\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: 47\r\n"
        "\r\n"
        "{\"username\": \"alice\", \"password\": \"secret123\"}";

    http::HttpRequest req = helper.test_parse(raw);
    assert(req.method == "POST");
    assert(req.path == "/login");
    assert(req.version == "HTTP/1.1");
    assert(req.get_header("Host") == "www.example.com");
    assert(req.get_header("Content-Type") == "application/json");
    assert(req.get_header("Content-Length") == "47");
    assert(req.body == "{\"username\": \"alice\", \"password\": \"secret123\"}");
    std::cout << "[Step 1] test_parsing_crlf passed!\n";
}

void test_parsing_lf() {
    HttpHandlerTestHelper helper;
    std::string raw = 
        "GET /index.html HTTP/1.1\n"
        "Host: localhost\n"
        "User-Agent: test\n"
        "\n"
        "Body content";

    http::HttpRequest req = helper.test_parse(raw);
    assert(req.method == "GET");
    assert(req.path == "/index.html");
    assert(req.get_header("host") == "localhost");
    assert(req.get_header("User-Agent") == "test");
    assert(req.body == "Body content");
    std::cout << "[Step 1] test_parsing_lf passed!\n";
}

int main() {
    std::cout << "--- Running Step 1: Parser Tests ---\n";
    test_parsing_crlf();
    test_parsing_lf();
    std::cout << "Step 1 tests passed successfully!\n";
    return 0;
}
