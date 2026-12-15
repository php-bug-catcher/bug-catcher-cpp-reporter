#pragma once

// ESP32 (Arduino framework) transport: HTTPClient over WiFiClientSecure, or WiFiClient for http://.
// Compiled only for Arduino builds, so the library stays usable in native/desktop builds.
#if defined(ARDUINO) && defined(ESP32)

#include <bugcatcher/HttpTransport.h>

#include <WiFiClient.h>
#include <WiFiClientSecure.h>

#include <cstdint>

namespace bugcatcher {

/// POSTs reports with HTTPClient.
///
/// - `https://` base URLs verify the server against `caCertPem` (a PEM root, e.g. ISRG Root X1 for
///   Let's Encrypt). There is no insecure mode: without a CA cert an https request fails (status 0).
/// - `http://` base URLs (LAN development server) use a plain WiFiClient.
/// - Returns 0 at once when WiFi is not connected, so a report never waits for a dead link.
///
/// Both pointers are kept, not copied: pass string literals or other static storage.
/// Blocking for up to `timeoutMs` (connect + response); call from a task, never from an ISR.
class ArduinoHttpTransport final : public HttpTransport {
public:
    ArduinoHttpTransport(const char* baseUrl, const char* caCertPem, std::uint16_t timeoutMs = 5000) noexcept;

    int post(std::string_view path, std::string_view json) override;

private:
    const char* baseUrl_;
    const char* caCertPem_;
    std::uint16_t timeoutMs_;
    bool secure_;
    WiFiClientSecure tlsClient_;
    WiFiClient plainClient_;
};

}  // namespace bugcatcher

#endif
