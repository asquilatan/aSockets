#include "handler.h"
#include <sstream>
#include <algorithm>
#include <cctype>

namespace http {

// Helper to trim whitespace
static std::string trim(const std::string& str) {
    auto start = str.begin();
    while (start != str.end() && std::isspace(static_cast<unsigned char>(*start))) {
        start++;
    }
    auto end = str.end();
    do {
        end--;
    } while (std::distance(start, end) > 0 && std::isspace(static_cast<unsigned char>(*end)));
    return std::string(start, end + 1);
}

// Helper to convert header keys to lowercase
static std::string to_lower(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    return str;
}

std::string HttpRequest::get_header(const std::string& name) const {
    auto it = headers.find(to_lower(name));
    if (it != headers.end()) {
        return it->second;
    }
    return "";
}

std::string HttpResponse::to_string() const {
    std::ostringstream oss;
    oss << version << " " << status_code << " " << status_text << "\r\n";
    for (const auto& [key, val] : headers) {
        oss << key << ": " << val << "\r\n";
    }
    if (!body.empty() && headers.find("Content-Length") == headers.end()) {
        oss << "Content-Length: " << body.size() << "\r\n";
    }
    oss << "\r\n";
    if (!body.empty()) {
        oss << body;
    }
    return oss.str();
}

HttpHandler::HttpHandler() {}

void HttpHandler::register_route(const std::string& method, const std::string& path, HandlerFunc handler) {
    routes_.push_back({to_lower(method), path, handler});
}

HttpRequest HttpHandler::parse_request(const std::string& raw_request) {
    HttpRequest req;
    if (raw_request.empty()) return req;

    // Detect division between headers and body: CRLF+CRLF or LF+LF
    std::string::size_type body_pos = raw_request.find("\r\n\r\n");
    std::string::size_type separator_len = 4;
    if (body_pos == std::string::npos) {
        body_pos = raw_request.find("\n\n");
        separator_len = 2;
    }

    std::string header_part = (body_pos != std::string::npos) ? raw_request.substr(0, body_pos) : raw_request;
    std::string body_part = (body_pos != std::string::npos) ? raw_request.substr(body_pos + separator_len) : "";

    // Split headers by line
    std::vector<std::string> lines;
    std::string::size_type pos = 0;
    std::string::size_type prev = 0;
    while ((pos = header_part.find('\n', prev)) != std::string::npos) {
        std::string line = header_part.substr(prev, pos - prev);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
        prev = pos + 1;
    }
    if (prev < header_part.size()) {
        std::string line = header_part.substr(prev);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }

    if (lines.empty()) return req;

    // Parse Request Line: METHOD PATH VERSION
    std::istringstream req_stream(lines[0]);
    req_stream >> req.method >> req.path >> req.version;

    // Parse Headers
    for (size_t i = 1; i < lines.size(); ++i) {
        const auto& line = lines[i];
        if (line.empty()) continue;
        auto colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = to_lower(trim(line.substr(0, colon)));
            std::string val = trim(line.substr(colon + 1));
            req.headers[key] = val;
        }
    }

    // Body parsing respecting Content-Length
    std::string content_length_str = req.get_header("Content-Length");
    if (!content_length_str.empty()) {
        try {
            size_t content_length = std::stoul(content_length_str);
            if (body_part.size() > content_length) {
                req.body = body_part.substr(0, content_length);
            } else {
                req.body = body_part;
            }
        } catch (...) {
            req.body = body_part;
        }
    } else {
        req.body = body_part;
    }

    return req;
}

HttpResponse HttpHandler::default_404_handler(const HttpRequest& request) {
    HttpResponse res;
    res.status_code = 404;
    res.status_text = "Not Found";
    res.headers["Content-Type"] = "text/plain";
    res.body = "Not found";
    return res;
}

std::string HttpHandler::handle_request(const std::string& raw_request) {
    HttpRequest req = parse_request(raw_request);
    std::string req_method_lower = to_lower(req.method);
    
    // Look for exact match
    for (const auto& r : routes_) {
        if (r.method == req_method_lower && r.path_pattern == req.path) {
            return r.handler(req).to_string();
        }
    }
    
    return default_404_handler(req).to_string();
}

bool HttpHandler::match_path(const std::string& pattern, const std::string& path) const {
    // Stub for Step 1
    return false;
}

} // namespace http
