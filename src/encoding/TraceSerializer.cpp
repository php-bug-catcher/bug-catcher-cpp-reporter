#include <bugcatcher/encoding/TraceSerializer.h>

#include <bugcatcher/Limits.h>
#include <bugcatcher/encoding/Utf8.h>

#include <algorithm>
#include <cstdint>

namespace bugcatcher::encoding {

namespace {

constexpr std::string_view kCodeframeClass = "Kregel\\ExceptionProbe\\Codeframe";

void writeUnsigned(std::uint64_t value, CharSink& out) noexcept {
    char digits[20];
    std::size_t count = 0;
    do {
        digits[count++] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0);
    while (count != 0) {
        out.put(digits[--count]);
    }
}

/// s:<bytes>:"<text>"; - PHP counts bytes, so the length is the sanitized byte size.
void writeString(std::string_view text, std::size_t maxBytes, CharSink& out) noexcept {
    out.write("s:");
    writeUnsigned(utf8::sanitizedSize(text, maxBytes), out);
    out.write(":\"");
    utf8::writeSanitized(text, maxBytes, out);
    out.write("\";");
}

void writeKey(std::string_view key, CharSink& out) noexcept { writeString(key, key.size(), out); }

void writeFrame(const Frame& frame, CharSink& out) noexcept {
    // properties in declaration order of Codeframe: file, line, frame, code
    out.write("O:");
    writeUnsigned(kCodeframeClass.size(), out);
    out.write(":\"");
    out.write(kCodeframeClass);
    out.write("\":4:{");
    writeKey("file", out);
    writeString(frame.file, limits::kFrameFileBytes, out);
    writeKey("line", out);
    out.write("i:");
    writeUnsigned(frame.line, out);
    out.put(';');
    writeKey("frame", out);
    writeString(frame.function, limits::kFrameFunctionBytes, out);
    writeKey("code", out);
    out.write("a:0:{}}");
}

}  // namespace

void serializeTrace(const Trace& trace, CharSink& out) noexcept {
    const std::size_t count = std::min(trace.size(), limits::kTraceFrames);
    out.write("a:");
    writeUnsigned(count, out);
    out.write(":{");
    for (std::size_t i = 0; i < count; ++i) {
        out.write("i:");
        writeUnsigned(i, out);
        out.put(';');
        writeFrame(trace.begin()[i], out);
    }
    out.put('}');
}

}  // namespace bugcatcher::encoding
