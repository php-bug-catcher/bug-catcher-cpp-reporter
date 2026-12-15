#pragma once

#include <bugcatcher/HttpTransport.h>

#include <string>

namespace bugcatcher {

struct CurlOptions {
    long connectTimeoutMs = 3000;
    long timeoutMs = 10000;
    /// PEM bundle to verify the server with; empty = libcurl's default CA store.
    std::string caInfoPath;
};

/// Desktop transport over libcurl (one easy handle per request). TLS is always verified.
/// libcurl must be initialised by the application (curl_global_init) before the first report.
class CurlHttpTransport final : public HttpTransport {
public:
    /// @param baseUrl e.g. "https://bugcatcher.example.com" (no trailing slash)
    explicit CurlHttpTransport(std::string baseUrl, CurlOptions options = {});

    int post(std::string_view path, std::string_view json) noexcept override;

private:
    std::string baseUrl_;
    CurlOptions options_;
};

}  // namespace bugcatcher
