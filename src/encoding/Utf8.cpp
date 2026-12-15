#include <bugcatcher/encoding/Utf8.h>

#include <cstdint>

namespace bugcatcher::encoding::utf8 {

namespace {

bool inRange(std::string_view text, std::size_t at, std::uint8_t low, std::uint8_t high) noexcept {
    if (at >= text.size()) {
        return false;
    }
    const auto byte = static_cast<std::uint8_t>(text[at]);
    return byte >= low && byte <= high;
}

/// Length of the well-formed sequence starting at `at` (Unicode table 3-7), 0 when it is not one.
std::size_t sequenceLength(std::string_view text, std::size_t at) noexcept {
    const auto lead = static_cast<std::uint8_t>(text[at]);
    if (lead < 0x80) {
        return 1;
    }
    // the allowed range of the second byte depends on the lead byte (no overlongs, no surrogates)
    std::uint8_t low = 0x80;
    std::uint8_t high = 0xBF;
    std::size_t length = 0;
    if (lead >= 0xC2 && lead <= 0xDF) {
        length = 2;
    } else if (lead >= 0xE0 && lead <= 0xEF) {
        length = 3;
        if (lead == 0xE0) {
            low = 0xA0;
        } else if (lead == 0xED) {
            high = 0x9F;
        }
    } else if (lead >= 0xF0 && lead <= 0xF4) {
        length = 4;
        if (lead == 0xF0) {
            low = 0x90;
        } else if (lead == 0xF4) {
            high = 0x8F;
        }
    } else {
        return 0;
    }
    if (!inRange(text, at + 1, low, high)) {
        return 0;
    }
    for (std::size_t i = 2; i < length; ++i) {
        if (!inRange(text, at + i, 0x80, 0xBF)) {
            return 0;
        }
    }
    return length;
}

/// Calls `emit(sequence)` for every sanitized sequence that fits `maxBytes`, returns the bytes emitted.
template <typename Emit>
std::size_t walk(std::string_view text, std::size_t maxBytes, Emit emit) noexcept {
    std::size_t written = 0;
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t length = sequenceLength(text, at);
        const std::size_t outLength = length == 0 ? 1 : length;
        if (written + outLength > maxBytes) {
            break;
        }
        emit(length == 0 ? std::string_view(&kReplacement, 1) : text.substr(at, length));
        written += outLength;
        at += outLength;
    }
    return written;
}

}  // namespace

void writeSanitized(std::string_view text, std::size_t maxBytes, CharSink& out) noexcept {
    walk(text, maxBytes, [&out](std::string_view sequence) { out.write(sequence); });
}

std::size_t sanitizedSize(std::string_view text, std::size_t maxBytes) noexcept {
    return walk(text, maxBytes, [](std::string_view) {});
}

}  // namespace bugcatcher::encoding::utf8
