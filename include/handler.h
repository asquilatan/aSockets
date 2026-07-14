#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

namespace http {

using HeaderMap = std::unordered_map<std::string, std::string>;

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    HeaderMap headers;
    std::string body;

    std::string get_header(const std::string& name) const;
};

struct HttpResponse {
    std::string version = "HTTP/1.1";
    int status_code = 200;
    std::string status_text = "OK";
    HeaderMap headers;
    std::string body;

    std::string to_string() const;
};

using HandlerFunc = std::function<HttpResponse(const HttpRequest&)>;

class HttpHandler {
public:
    HttpHandler();
    void register_route(const std::string& method, const std::string& path, HandlerFunc handler);
    std::string handle_request(const std::string& raw_request);

protected:
    HttpRequest parse_request(const std::string& raw_request);
    HttpResponse default_404_handler(const HttpRequest& request);
    
    // Internal path wildcard matching helper
    bool match_path(const std::string& pattern, const std::string& path) const;

private:

    struct Route {
        std::string method;
        std::string path_pattern;
        HandlerFunc handler;
    };
    std::vector<Route> routes_;
};

} // namespace http
