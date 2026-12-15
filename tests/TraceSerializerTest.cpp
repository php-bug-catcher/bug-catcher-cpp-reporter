#include "TestHarness.h"

#include <bugcatcher/Limits.h>
#include <bugcatcher/encoding/CharSink.h>
#include <bugcatcher/encoding/TraceSerializer.h>

#include <string>
#include <vector>

using namespace bugcatcher;
using namespace bugcatcher::encoding;

namespace {

std::string serialize(const Trace& trace) {
    static char buffer[64 * 1024];
    FixedBuffer out(buffer, sizeof(buffer));
    serializeTrace(trace, out);
    EXPECT_TRUE(!out.overflowed());
    return std::string(out.view());
}

}  // namespace

// Golden value produced by PHP itself:
//   serialize([new Codeframe("0x400d1234", 0, [], "loopTask"), new Codeframe("/src/ž.cpp", 42, [], "")])
// and checked to round-trip through the server's StackTraceParser::parse().
TEST(trace_matches_php_serialize_of_codeframes_byte_for_byte) {
    const Frame frames[] = {{"0x400d1234", 0, "loopTask"}, {"/src/\xC5\xBE.cpp", 42, ""}};
    EXPECT_STR_EQ(
        "a:2:{i:0;O:31:\"Kregel\\ExceptionProbe\\Codeframe\":4:{s:4:\"file\";s:10:\"0x400d1234\";s:4:\"line\";i:0;"
        "s:5:\"frame\";s:8:\"loopTask\";s:4:\"code\";a:0:{}}i:1;O:31:\"Kregel\\ExceptionProbe\\Codeframe\":4:{"
        "s:4:\"file\";s:11:\"/src/\xC5\xBE.cpp\";s:4:\"line\";i:42;s:5:\"frame\";s:0:\"\";s:4:\"code\";a:0:{}}}",
        serialize(frames));
}

TEST(trace_empty_is_an_empty_php_array) {
    EXPECT_STR_EQ("a:0:{}", serialize(Trace()));
}

TEST(trace_string_lengths_count_sanitized_bytes) {
    const Frame frames[] = {{"a\xFF" "b", 1, ""}};
    const std::string out = serialize(frames);
    EXPECT_TRUE(out.find("s:3:\"a?b\";") != std::string::npos);
}

TEST(trace_cuts_long_texts_and_counts_the_cut_length) {
    const std::string longFile(limits::kFrameFileBytes + 50, 'f');
    const Frame frames[] = {{longFile, 1, ""}};
    const std::string expected =
        "s:" + std::to_string(limits::kFrameFileBytes) + ":\"" + std::string(limits::kFrameFileBytes, 'f') + "\";";
    EXPECT_TRUE(serialize(frames).find(expected) != std::string::npos);
}

TEST(trace_keeps_at_most_the_frame_limit) {
    std::vector<Frame> frames(limits::kTraceFrames + 5, Frame{"0x1", 0, ""});
    const std::string out = serialize(Trace(frames.data(), frames.size()));
    EXPECT_STR_EQ("a:" + std::to_string(limits::kTraceFrames) + ":{", out.substr(0, 6));
}
