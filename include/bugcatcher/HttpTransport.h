#pragma once

#include <string_view>

namespace bugcatcher {

/// Sends one JSON request to the Bug Catcher server. Implementations own the base URL, TLS and
/// timeouts; the reporter only knows API paths.
///
/// Adapters shipped with the library: ArduinoHttpTransport (ESP32) and CurlHttpTransport (desktop).
/// Wrapping an existing HTTP client of the host application takes a few lines.
class HttpTransport {
public:
    virtual ~HttpTransport() = default;

    /// POSTs `json` to base URL + `path` (e.g. "/api/record_logs") with
    /// `Content-Type: application/json` and `Accept: application/json`.
    /// The response body is not needed and may be discarded.
    ///
    /// @return the HTTP status code, or 0 when there was no response (no network, DNS, TLS, timeout).
    ///         Should not throw; if it does anyway, the reporter swallows it (when exceptions are on).
    virtual int post(std::string_view path, std::string_view json) = 0;

protected:
    HttpTransport() = default;
    HttpTransport(const HttpTransport&) = default;
    HttpTransport& operator=(const HttpTransport&) = default;
};

}  // namespace bugcatcher
