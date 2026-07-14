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

void test_exact_routing() {
    http::HttpHandler handler;
    handler.register_route("POST", "/login", [](const http::HttpRequest& req) {
        http::HttpResponse res;
        res.status_code = 200;
        res.status_text = "OK";
        res.headers["Content-Type"] = "application/json";
        res.body = "{\"status\":\"success\"}";
        return res;
    });

    std::string request = 
        "POST /login HTTP/1.1\r\n"
        "Content-Length: 0\r\n"
        "\r\n";

    std::string response = handler.handle_request(request);
    assert(response.find("200 OK") != std::string::npos);
    assert(response.find("{\"status\":\"success\"}") != std::string::npos);
    
    // Unmatched route returning 404
    std::string request_404 = 
        "GET /dashboard HTTP/1.1\r\n"
        "\r\n";
    std::string response_404 = handler.handle_request(request_404);
    assert(response_404.find("404 Not Found") != std::string::npos);
    assert(response_404.find("Not found") != std::string::npos);

    std::cout << "[Step 2] test_exact_routing passed!\n";
}

void test_wildcard_routing() {
    http::HttpHandler handler;
    
    // Register wildcard route for /users/*/profile
    handler.register_route("GET", "/users/*/profile", [](const http::HttpRequest& req) {
        http::HttpResponse res;
        res.status_code = 200;
        res.status_text = "OK";
        res.headers["Content-Type"] = "text/plain";
        res.body = "Profile details for dynamic user";
        return res;
    });

    // Register catch-all wildcard route for /files/*
    handler.register_route("GET", "/files/*", [](const http::HttpRequest& req) {
        http::HttpResponse res;
        res.status_code = 200;
        res.status_text = "OK";
        res.headers["Content-Type"] = "text/plain";
        res.body = "File contents of " + req.path;
        return res;
    });

    // Match /users/alice/profile
    std::string req1 = "GET /users/alice/profile HTTP/1.1\r\n\r\n";
    std::string res1 = handler.handle_request(req1);
    assert(res1.find("200 OK") != std::string::npos);
    assert(res1.find("Profile details for dynamic user") != std::string::npos);

    // Match /users/bob/profile
    std::string req2 = "GET /users/bob/profile HTTP/1.1\r\n\r\n";
    std::string res2 = handler.handle_request(req2);
    assert(res2.find("200 OK") != std::string::npos);

    // Does not match /users/alice/settings (different suffix)
    std::string req3 = "GET /users/alice/settings HTTP/1.1\r\n\r\n";
    std::string res3 = handler.handle_request(req3);
    assert(res3.find("404 Not Found") != std::string::npos);

    // Match catch-all /files/assets/logo.png
    std::string req4 = "GET /files/assets/logo.png HTTP/1.1\r\n\r\n";
    std::string res4 = handler.handle_request(req4);
    assert(res4.find("200 OK") != std::string::npos);
    assert(res4.find("File contents of /files/assets/logo.png") != std::string::npos);

    std::cout << "[Step 3] test_wildcard_routing passed!\n";
}

int main() {
    std::cout << "--- Running Step 1: Parser Tests ---\n";
    test_parsing_crlf();
    test_parsing_lf();
    std::cout << "Step 1 tests passed successfully!\n\n";

    std::cout << "--- Running Step 2: Exact Routing Tests ---\n";
    test_exact_routing();
    std::cout << "Step 2 tests passed successfully!\n\n";

    std::cout << "--- Running Step 3: Wildcard Routing Tests ---\n";
    test_wildcard_routing();
    std::cout << "Step 3 tests passed successfully!\n";
    return 0;
}
