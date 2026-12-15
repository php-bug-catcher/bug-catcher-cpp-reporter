#include "TestHarness.h"

#include <bugcatcher/encoding/CharSink.h>
#include <bugcatcher/encoding/Utf8.h>

#include <string>

using namespace bugcatcher::encoding;

namespace {

std::string sanitize(std::string_view text, std::size_t maxBytes) {
    char buffer[256];
    FixedBuffer out(buffer, sizeof(buffer));
    utf8::writeSanitized(text, maxBytes, out);
    EXPECT_EQ(out.view().size(), utf8::sanitizedSize(text, maxBytes));
    return std::string(out.view());
}

}  // namespace

TEST(utf8_keeps_valid_text_of_every_sequence_length) {
    const std::string text = "a\xC5\xBE\xE2\x82\xAC\xF0\x9F\x90\xA3";  // a ž € 🐣
    EXPECT_STR_EQ(text, sanitize(text, 100));
}

TEST(utf8_cut_never_splits_a_two_byte_character) {
    EXPECT_STR_EQ("ab", sanitize("ab\xC5\xBE", 3));
    EXPECT_STR_EQ("ab\xC5\xBE", sanitize("ab\xC5\xBE", 4));
}

TEST(utf8_cut_never_splits_a_four_byte_character) {
    const std::string chick = "\xF0\x9F\x90\xA3";
    for (std::size_t max = 1; max < 4; ++max) {
        EXPECT_STR_EQ("x", sanitize("x" + chick, max));
    }
    EXPECT_STR_EQ("x" + chick, sanitize("x" + chick, 5));
}

TEST(utf8_replaces_invalid_bytes_one_for_one) {
    EXPECT_STR_EQ("a?b", sanitize("a\x80" "b", 10));           // stray continuation byte
    EXPECT_STR_EQ("??", sanitize("\xC0\xAF", 10));             // overlong "/"
    EXPECT_STR_EQ("???", sanitize("\xED\xA0\x80", 10));        // UTF-16 surrogate
    EXPECT_STR_EQ("????", sanitize("\xF4\x90\x80\x80", 10));   // above U+10FFFF
    EXPECT_STR_EQ("?", sanitize("\xFF", 10));
}

TEST(utf8_replaces_a_sequence_cut_off_by_the_end_of_input) {
    EXPECT_STR_EQ("ok??", sanitize("ok\xE2\x82", 10));
}

TEST(utf8_zero_budget_writes_nothing) {
    EXPECT_STR_EQ("", sanitize("abc", 0));
}
