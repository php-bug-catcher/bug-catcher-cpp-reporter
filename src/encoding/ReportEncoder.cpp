#include <bugcatcher/encoding/ReportEncoder.h>

#include <bugcatcher/Limits.h>
#include <bugcatcher/encoding/CharSink.h>
#include <bugcatcher/encoding/TraceSerializer.h>
#include <bugcatcher/encoding/Utf8.h>

#include <cstdint>

namespace bugcatcher::encoding {

namespace {

/// Writes the JSON object field by field, taking care of separators and string escaping.
class JsonObjectWriter {
public:
    explicit JsonObjectWriter(CharSink& out) noexcept : out_(out), escaper_(out) { out_.put('{'); }

    void text(std::string_view key, std::string_view value, std::size_t maxBytes) noexcept {
        beginField(key);
        out_.put('"');
        utf8::writeSanitized(value, maxBytes, escaper_);
        out_.put('"');
    }

    void number(std::string_view key, std::uint32_t value) noexcept {
        beginField(key);
        char digits[10];
        std::size_t count = 0;
        do {
            digits[count++] = static_cast<char>('0' + value % 10);
            value /= 10;
        } while (value != 0);
        while (count != 0) {
            out_.put(digits[--count]);
        }
    }

    void trace(std::string_view key, const Trace& trace) noexcept {
        beginField(key);
        out_.put('"');
        serializeTrace(trace, escaper_);
        out_.put('"');
    }

    void close() noexcept { out_.put('}'); }

private:
    void beginField(std::string_view key) noexcept {
        if (!first_) {
            out_.put(',');
        }
        first_ = false;
        out_.put('"');
        out_.write(key);  // keys are fixed ASCII identifiers, nothing to escape
        out_.write("\":");
    }

    CharSink& out_;
    JsonStringEscaper escaper_;
    bool first_ = true;
};

}  // namespace

EncodedRequest encodeReport(const Report& report, char* buffer, std::size_t capacity, TraceMode traceMode) noexcept {
    const bool withTrace = traceMode == TraceMode::Include && !report.trace.empty();
    const std::string_view message = report.message.empty() ? kEmptyMessagePlaceholder : report.message;

    FixedBuffer out(buffer, capacity);
    JsonObjectWriter json(out);
    json.text("message", message, limits::kMessageBytes);
    json.number("level", levelCode(report.level));
    json.text("projectCode", report.projectCode, limits::kProjectCodeBytes);
    json.text("requestUri", report.requestUri, limits::kRequestUriBytes);
    if (!report.code.empty()) {
        json.text("code", report.code, limits::kCodeBytes);
    }
    if (withTrace) {
        json.trace("stackTrace", report.trace);
    }
    json.close();

    const std::string_view path = withTrace ? kRecordLogTracesPath : kRecordLogsPath;
    if (out.overflowed()) {
        return {path, {}};
    }
    return {path, out.view()};
}

}  // namespace bugcatcher::encoding
