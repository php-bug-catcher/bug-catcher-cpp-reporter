#include "TestHarness.h"

#include <bugcatcher/encoding/CharSink.h>

#include <string>

using namespace bugcatcher::encoding;

namespace {

std::string escape(std::string_view text) {
    char buffer[256];
    FixedBuffer out(buffer, sizeof(buffer));
    JsonStringEscaper escaper(out);
    escaper.write(text);
    return std::string(out.view());
}

}  // namespace

TEST(json_escapes_quote_and_backslash) {
    EXPECT_STR_EQ(R"(say \"hi\" C:\\temp)", escape(R"(say "hi" C:\temp)"));
}

TEST(json_escapes_named_control_characters) {
    EXPECT_STR_EQ(R"(\b\f\n\r\t)", escape("\b\f\n\r\t"));
}

TEST(json_escapes_other_control_characters_as_unicode) {
    EXPECT_STR_EQ(R"(\u0000\u0001\u001f)", escape(std::string_view("\0\x01\x1F", 3)));
}

TEST(json_leaves_slash_del_and_utf8_alone) {
    EXPECT_STR_EQ("/api \x7F \xC5\xBE", escape("/api \x7F \xC5\xBE"));
}

TEST(fixed_buffer_reports_overflow_and_keeps_what_fits) {
    char buffer[3];
    FixedBuffer out(buffer, sizeof(buffer));
    out.write("abcd");
    EXPECT_TRUE(out.overflowed());
    EXPECT_STR_EQ("abc", out.view());
}

TEST(fixed_buffer_without_storage_only_overflows) {
    FixedBuffer out(nullptr, 10);
    out.put('a');
    EXPECT_TRUE(out.overflowed());
    EXPECT_EQ(std::size_t{0}, out.view().size());
}
