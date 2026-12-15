#include <bugcatcher/arduino/ArduinoHttpTransport.h>

#if defined(ARDUINO) && defined(ESP32)

#include <HTTPClient.h>
#include <WiFi.h>

#include <cstring>

namespace bugcatcher {

namespace {

bool startsWith(const char* text, const char* prefix) noexcept {
    return text != nullptr && std::strncmp(text, prefix, std::strlen(prefix)) == 0;
}

}  // namespace

ArduinoHttpTransport::ArduinoHttpTransport(const char* baseUrl, const char* caCertPem, std::uint16_t timeoutMs) noexcept
    : baseUrl_(baseUrl), caCertPem_(caCertPem), timeoutMs_(timeoutMs), secure_(startsWith(baseUrl, "https://")) {
    if (secure_ && caCertPem_ != nullptr) {
        tlsClient_.setCACert(caCertPem_);
    }
}

int ArduinoHttpTransport::post(std::string_view path, std::string_view json) {
    if (baseUrl_ == nullptr || WiFi.status() != WL_CONNECTED) {
        return 0;
    }
    if (secure_ && caCertPem_ == nullptr) {
        return 0;  // refuse to send over unverified TLS
    }

    String url(baseUrl_);
    url.concat(path.data(), static_cast<unsigned int>(path.size()));

    HTTPClient http;
    http.setConnectTimeout(timeoutMs_);
    http.setTimeout(timeoutMs_);
    http.setReuse(false);
    const bool begun = secure_ ? http.begin(tlsClient_, url) : http.begin(plainClient_, url);
    if (!begun) {
        return 0;
    }
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    // HTTPClient takes a non-const pointer but only reads the payload
    auto* payload = reinterpret_cast<std::uint8_t*>(const_cast<char*>(json.data()));
    const int status = http.POST(payload, json.size());
    http.end();
    return status > 0 ? status : 0;  // negative values are HTTPClient's own connection errors
}

}  // namespace bugcatcher

#endif
