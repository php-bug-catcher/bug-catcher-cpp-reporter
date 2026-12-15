#pragma once

#include <bugcatcher/HttpTransport.h>
#include <bugcatcher/Level.h>
#include <bugcatcher/Report.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string_view>

namespace bugcatcher {

enum class SendStatus : std::uint8_t {
    Sent,             ///< The server stored the report (2xx, normally 201).
    Rejected,         ///< The server answered with an error (404 unknown project, 422 invalid, 5xx...).
    TransportFailed,  ///< No response: no network, TLS failure, timeout (or the transport threw).
    BufferTooSmall,   ///< The report did not fit the request buffer even without its trace.
    NotConfigured,    ///< No project code: the server would reject every report.
    Busy,             ///< Called while already sending (re-entrance from the transport); dropped.
};

struct SendResult {
    SendStatus status = SendStatus::NotConfigured;
    /// HTTP status as returned by the transport, 0 when nothing came back or nothing was sent.
    int httpStatus = 0;
    /// The trace was dropped to make the report fit the buffer.
    bool traceDropped = false;

    bool sent() const noexcept { return status == SendStatus::Sent; }
};

/// Sends reports to Bug Catcher through an HttpTransport.
///
/// - Never throws and never allocates: the JSON is built in a caller provided buffer
///   (see StaticReporter for one that owns it).
/// - A report with a trace that does not fit the buffer is sent without the trace rather than lost.
/// - Not thread-safe (one buffer); use one reporter per task/thread or guard it.
/// - Blocking: it takes as long as the transport's timeout at worst. Never call it from an ISR.
class Reporter {
public:
    /// @param transport   delivers the request; must outlive the reporter
    /// @param projectCode code of the Bug Catcher project (Projects → code), used when a report has none
    /// @param buffer      request buffer, must outlive the reporter; 2 KB fits any trace-less report
    ///                    of ordinary text, 4 KB leaves room for a trace
    Reporter(HttpTransport& transport, std::string_view projectCode, char* buffer, std::size_t capacity) noexcept;

    Reporter(const Reporter&) = delete;
    Reporter& operator=(const Reporter&) = delete;

    /// Sent as `requestUri` when a report has none, e.g. "tamagoci fw 1.4.2" or the command line.
    void setDefaultRequestUri(std::string_view requestUri) noexcept { defaultRequestUri_ = requestUri; }

    SendResult send(const Report& report) noexcept;

    SendResult report(Level level, std::string_view message) noexcept;
    /// Level::Error (400).
    SendResult reportError(std::string_view message) noexcept;
    /// Sends `exception.what()`; Level::Critical (500) like the PHP reporters.
    SendResult reportException(const std::exception& exception, Level level = Level::Critical) noexcept;

private:
    int post(std::string_view path, std::string_view body) noexcept;

    HttpTransport& transport_;
    std::string_view projectCode_;
    std::string_view defaultRequestUri_;
    char* buffer_;
    std::size_t capacity_;
    bool busy_ = false;
};

namespace detail {
template <std::size_t Capacity>
struct BufferStorage {
    std::array<char, Capacity> storage{};
};
}  // namespace detail

/// A Reporter that owns its request buffer. Make it a global or static on a microcontroller so the
/// buffer lives in .bss instead of on a small task stack.
template <std::size_t Capacity = 4096>
class StaticReporter final : private detail::BufferStorage<Capacity>, public Reporter {
public:
    StaticReporter(HttpTransport& transport, std::string_view projectCode) noexcept
        : detail::BufferStorage<Capacity>(),
          Reporter(transport, projectCode, this->storage.data(), this->storage.size()) {}
};

}  // namespace bugcatcher
