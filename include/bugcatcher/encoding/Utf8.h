#pragma once

#include <bugcatcher/encoding/CharSink.h>

#include <cstddef>
#include <string_view>

namespace bugcatcher::encoding::utf8 {

/// The byte that stands in for every byte that is not part of a valid UTF-8 sequence. One byte for
/// one byte, so sanitizing never changes a length.
constexpr char kReplacement = '?';

/// Writes `text` to `out` as valid UTF-8 of at most `maxBytes` bytes: invalid bytes (stray
/// continuation bytes, overlong forms, surrogates, code points above U+10FFFF, cut sequences) become
/// kReplacement, and the text is cut before the first sequence that would cross `maxBytes`, so a
/// multi-byte character is never split.
void writeSanitized(std::string_view text, std::size_t maxBytes, CharSink& out) noexcept;

/// The number of bytes writeSanitized() would write for the same arguments.
std::size_t sanitizedSize(std::string_view text, std::size_t maxBytes) noexcept;

}  // namespace bugcatcher::encoding::utf8
