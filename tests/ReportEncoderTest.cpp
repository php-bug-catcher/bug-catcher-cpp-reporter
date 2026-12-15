#include "TestHarness.h"

#include <bugcatcher/Limits.h>
#include <bugcatcher/encoding/ReportEncoder.h>

#include <string>

using namespace bugcatcher;
using namespace bugcatcher::encoding;

namespace {

char buffer[16 * 1024];

Report base() { return Report::of(Level::Critical, "boom").withProjectCode("tamagoci").withRequestUri("/x"); }

}  // namespace

// The body the PHP CurlReporter sends, field for field and in the same order.
TEST(encoder_plain_report_matches_the_record_logs_api) {
    const auto request = encodeReport(base(), buffer, sizeof(buffer));
    EXPECT_TRUE(request.ok());
    EXPECT_STR_EQ("/api/record_logs", request.path);
    EXPECT_STR_EQ(R"({"message":"boom","level":500,"projectCode":"tamagoci","requestUri":"/x"})", request.body);
}

TEST(encoder_sends_the_monolog_level_number) {
    const auto request = encodeReport(base().withCode("E1"), buffer, sizeof(buffer));
    EXPECT_STR_EQ(R"({"message":"boom","level":500,"projectCode":"tamagoci","requestUri":"/x","code":"E1"})",
                  request.body);
    Report info = base();
    info.level = Level::Info;
    EXPECT_TRUE(std::string(encodeReport(info, buffer, sizeof(buffer)).body).find("\"level\":200,") !=
                std::string::npos);
}

TEST(encoder_always_sends_request_uri_even_empty) {
    const auto request = encodeReport(base().withRequestUri(""), buffer, sizeof(buffer));
    EXPECT_STR_EQ(R"({"message":"boom","level":500,"projectCode":"tamagoci","requestUri":""})", request.body);
}

TEST(encoder_report_with_trace_goes_to_the_trace_endpoint) {
    const Frame frames[] = {{"0x400d1234", 0, "loopTask"}};
    const auto request = encodeReport(base().withTrace(frames), buffer, sizeof(buffer));
    EXPECT_STR_EQ("/api/record_log_traces", request.path);
    EXPECT_STR_EQ(R"({"message":"boom","level":500,"projectCode":"tamagoci","requestUri":"/x","stackTrace":")"
                  R"(a:1:{i:0;O:31:\"Kregel\\ExceptionProbe\\Codeframe\":4:{s:4:\"file\";s:10:\"0x400d1234\";)"
                  R"(s:4:\"line\";i:0;s:5:\"frame\";s:8:\"loopTask\";s:4:\"code\";a:0:{}}}"})",
                  request.body);
}

TEST(encoder_omit_mode_sends_a_traced_report_to_record_logs) {
    const Frame frames[] = {{"0x1", 0, ""}};
    const auto request = encodeReport(base().withTrace(frames), buffer, sizeof(buffer), TraceMode::Omit);
    EXPECT_STR_EQ("/api/record_logs", request.path);
    EXPECT_TRUE(std::string(request.body).find("stackTrace") == std::string::npos);
}

TEST(encoder_escapes_message_text) {
    const Report quoted = Report::of(Level::Error, "a \"b\"\n\\c").withProjectCode("p");
    EXPECT_STR_EQ(R"({"message":"a \"b\"\n\\c","level":400,"projectCode":"p","requestUri":""})",
                  encodeReport(quoted, buffer, sizeof(buffer)).body);
}

TEST(encoder_cuts_message_to_750_bytes_at_a_utf8_boundary) {
    // 749 ASCII bytes followed by "ž" (2 bytes): the ž would end at byte 751, so it goes entirely
    const std::string message = std::string(749, 'm') + "\xC5\xBE" + "tail";
    const auto request = encodeReport(Report::of(Level::Error, message).withProjectCode("p"), buffer, sizeof(buffer));
    EXPECT_STR_EQ(R"({"message":")" + std::string(749, 'm') + R"(","level":400,"projectCode":"p","requestUri":""})",
                  request.body);
}

TEST(encoder_cut_counts_raw_bytes_not_escaped_ones) {
    const std::string message(limits::kMessageBytes + 10, '"');
    const auto request = encodeReport(Report::of(Level::Error, message).withProjectCode("p"), buffer, sizeof(buffer));
    std::string escaped;
    for (std::size_t i = 0; i < limits::kMessageBytes; ++i) {
        escaped += "\\\"";
    }
    EXPECT_TRUE(std::string(request.body).find(R"({"message":")" + escaped + R"(",)") == 0);
}

TEST(encoder_cuts_every_field_to_its_server_limit) {
    const std::string longText(3000, 'x');
    const auto request = encodeReport(
        Report::of(Level::Error, "m").withProjectCode(longText).withRequestUri(longText).withCode(longText), buffer,
        sizeof(buffer));
    const std::string expected = R"({"message":"m","level":400,"projectCode":")" + std::string(50, 'x') +
                                 R"(","requestUri":")" + std::string(1500, 'x') + R"(","code":")" +
                                 std::string(15, 'x') + R"("})";
    EXPECT_STR_EQ(expected, request.body);
}

TEST(encoder_replaces_an_empty_message_the_server_would_reject) {
    const auto request = encodeReport(Report::of(Level::Error, "").withProjectCode("p"), buffer, sizeof(buffer));
    EXPECT_STR_EQ(R"json({"message":"(empty message)","level":400,"projectCode":"p","requestUri":""})json", request.body);
}

TEST(encoder_makes_invalid_utf8_valid_json) {
    const auto request = encodeReport(Report::of(Level::Error, "bad \xFF byte").withProjectCode("p"), buffer,
                                      sizeof(buffer));
    EXPECT_STR_EQ(R"({"message":"bad ? byte","level":400,"projectCode":"p","requestUri":""})", request.body);
}

TEST(encoder_returns_no_body_when_the_buffer_is_too_small) {
    char tiny[20];
    const auto request = encodeReport(base(), tiny, sizeof(tiny));
    EXPECT_TRUE(!request.ok());
    EXPECT_STR_EQ("", request.body);
}

TEST(encoder_fits_exactly_sized_buffer) {
    constexpr std::string_view expected = R"({"message":"boom","level":500,"projectCode":"tamagoci","requestUri":"/x"})";
    char exact[expected.size()];
    EXPECT_STR_EQ(expected, encodeReport(base(), exact, sizeof(exact)).body);
}
