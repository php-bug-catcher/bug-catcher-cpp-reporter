#include <bugcatcher/Reporter.h>

#include <bugcatcher/encoding/ReportEncoder.h>

namespace bugcatcher {

namespace {

/// Clears the re-entrance flag on every way out of send().
class BusyGuard {
public:
    explicit BusyGuard(bool& busy) noexcept : busy_(busy) { busy_ = true; }
    ~BusyGuard() { busy_ = false; }
    BusyGuard(const BusyGuard&) = delete;
    BusyGuard& operator=(const BusyGuard&) = delete;

private:
    bool& busy_;
};

SendStatus classify(int httpStatus) noexcept {
    if (httpStatus <= 0) {
        return SendStatus::TransportFailed;
    }
    return httpStatus >= 200 && httpStatus < 300 ? SendStatus::Sent : SendStatus::Rejected;
}

}  // namespace

Reporter::Reporter(HttpTransport& transport, std::string_view projectCode, char* buffer, std::size_t capacity) noexcept
    : transport_(transport), projectCode_(projectCode), buffer_(buffer), capacity_(buffer ? capacity : 0) {}

SendResult Reporter::send(const Report& report) noexcept {
    SendResult result;
    if (busy_) {
        result.status = SendStatus::Busy;
        return result;
    }
    Report complete = report;
    if (complete.projectCode.empty()) {
        complete.projectCode = projectCode_;
    }
    if (complete.requestUri.empty()) {
        complete.requestUri = defaultRequestUri_;
    }
    if (complete.projectCode.empty()) {
        result.status = SendStatus::NotConfigured;
        return result;
    }

    const BusyGuard guard(busy_);
    auto request = encoding::encodeReport(complete, buffer_, capacity_, encoding::TraceMode::Include);
    if (!request.ok() && !complete.trace.empty()) {
        // a report without its trace is still far better than none
        request = encoding::encodeReport(complete, buffer_, capacity_, encoding::TraceMode::Omit);
        result.traceDropped = true;
    }
    if (!request.ok()) {
        result.status = SendStatus::BufferTooSmall;
        return result;
    }

    result.httpStatus = post(request.path, request.body);
    result.status = classify(result.httpStatus);
    return result;
}

SendResult Reporter::report(Level level, std::string_view message) noexcept {
    return send(Report::of(level, message));
}

SendResult Reporter::reportError(std::string_view message) noexcept { return report(Level::Error, message); }

SendResult Reporter::reportException(const std::exception& exception, Level level) noexcept {
    const char* what = exception.what();
    return report(level, what ? std::string_view(what) : std::string_view());
}

int Reporter::post(std::string_view path, std::string_view body) noexcept {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    try {
        return transport_.post(path, body);
    } catch (...) {
        return 0;  // reporting must never take the host down
    }
#else
    return transport_.post(path, body);
#endif
}

}  // namespace bugcatcher
