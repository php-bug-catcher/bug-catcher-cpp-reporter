#pragma once

#include <bugcatcher/Level.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace bugcatcher {

/// One stack frame. On a desktop it is a source location; on a microcontroller usually just a code
/// address (e.g. file = "0x400d1234", line = 0), which the developer resolves with addr2line.
struct Frame {
    std::string_view file;
    std::uint32_t line = 0;
    std::string_view function;
};

/// A non-owning view of frames, innermost (the failing one) first. C++17 has no std::span.
class Trace {
public:
    constexpr Trace() noexcept = default;
    constexpr Trace(const Frame* frames, std::size_t size) noexcept : frames_(frames), size_(frames ? size : 0) {}
    template <std::size_t N>
    constexpr Trace(const Frame (&frames)[N]) noexcept : frames_(frames), size_(N) {}  // NOLINT: implicit on purpose

    constexpr const Frame* begin() const noexcept { return frames_; }
    constexpr const Frame* end() const noexcept { return frames_ + size_; }
    constexpr std::size_t size() const noexcept { return size_; }
    constexpr bool empty() const noexcept { return size_ == 0; }

private:
    const Frame* frames_ = nullptr;
    std::size_t size_ = 0;
};

/// What goes to Bug Catcher. All texts are views: the caller keeps them alive until the report is sent.
/// Over-long texts are cut by the encoder, so callers never need to pre-trim them.
///
/// Built fluently, e.g.
///     Report::of(Level::Error, "content download failed").withCode("E_CONTENT").withRequestUri("/api/pack")
struct Report {
    Level level = Level::Error;
    std::string_view message;
    /// Empty = the reporter's configured project.
    std::string_view projectCode;
    /// Where it happened: a request URI on a server, a command line or a device/firmware label elsewhere.
    /// Empty = the reporter's default.
    std::string_view requestUri;
    /// Optional short label (≤ 15 characters), shown as a chip next to the message.
    std::string_view code;
    /// Optional; a non-empty trace switches the request to the trace endpoint.
    Trace trace;

    [[nodiscard]] static constexpr Report of(Level level, std::string_view message) noexcept {
        Report report;
        report.level = level;
        report.message = message;
        return report;
    }

    [[nodiscard]] constexpr Report withProjectCode(std::string_view value) const noexcept {
        Report copy = *this;
        copy.projectCode = value;
        return copy;
    }
    [[nodiscard]] constexpr Report withRequestUri(std::string_view value) const noexcept {
        Report copy = *this;
        copy.requestUri = value;
        return copy;
    }
    [[nodiscard]] constexpr Report withCode(std::string_view value) const noexcept {
        Report copy = *this;
        copy.code = value;
        return copy;
    }
    [[nodiscard]] constexpr Report withTrace(Trace value) const noexcept {
        Report copy = *this;
        copy.trace = value;
        return copy;
    }
};

}  // namespace bugcatcher
