#include "FakeTransport.h"
#include "TestHarness.h"

#include <bugcatcher/Reporter.h>

#include <stdexcept>
#include <string>

using namespace bugcatcher;

TEST(reporter_sends_report_error_at_error_level_with_the_project) {
    FakeTransport transport;
    StaticReporter<1024> reporter(transport, "tamagoci");
    const SendResult result = reporter.reportError("content download failed");
    EXPECT_TRUE(result.sent());
    EXPECT_EQ(201, result.httpStatus);
    EXPECT_EQ(std::size_t{1}, transport.requests.size());
    EXPECT_STR_EQ("/api/record_logs", transport.requests[0].path);
    EXPECT_STR_EQ(R"({"message":"content download failed","level":400,"projectCode":"tamagoci","requestUri":""})",
                  transport.requests[0].json);
}

TEST(reporter_sends_exceptions_as_critical_like_the_php_reporter) {
    FakeTransport transport;
    StaticReporter<1024> reporter(transport, "p");
    reporter.reportException(std::runtime_error("disk full"));
    EXPECT_STR_EQ(R"({"message":"disk full","level":500,"projectCode":"p","requestUri":""})",
                  transport.requests[0].json);
}

TEST(reporter_fills_in_the_default_request_uri_but_keeps_an_explicit_one) {
    FakeTransport transport;
    StaticReporter<1024> reporter(transport, "p");
    reporter.setDefaultRequestUri("fw 1.4.2");
    reporter.report(Level::Warning, "a");
    reporter.send(Report::of(Level::Warning, "b").withRequestUri("/api/sync").withProjectCode("other"));
    EXPECT_STR_EQ(R"({"message":"a","level":300,"projectCode":"p","requestUri":"fw 1.4.2"})",
                  transport.requests[0].json);
    EXPECT_STR_EQ(R"({"message":"b","level":300,"projectCode":"other","requestUri":"/api/sync"})",
                  transport.requests[1].json);
}

TEST(reporter_classifies_server_errors_as_rejected) {
    for (const int status : {400, 404, 422, 500}) {
        FakeTransport transport(status);
        StaticReporter<1024> reporter(transport, "p");
        const SendResult result = reporter.reportError("x");
        EXPECT_TRUE(result.status == SendStatus::Rejected);
        EXPECT_EQ(status, result.httpStatus);
    }
}

TEST(reporter_classifies_no_response_as_transport_failure) {
    FakeTransport transport(0);
    StaticReporter<1024> reporter(transport, "p");
    EXPECT_TRUE(reporter.reportError("x").status == SendStatus::TransportFailed);
}

TEST(reporter_swallows_a_throwing_transport) {
    FakeTransport transport;
    transport.throws = true;
    StaticReporter<1024> reporter(transport, "p");
    const SendResult result = reporter.reportError("x");
    EXPECT_TRUE(result.status == SendStatus::TransportFailed);
    // and it is usable again afterwards (the busy flag was released)
    transport.throws = false;
    EXPECT_TRUE(reporter.reportError("y").sent());
}

TEST(reporter_without_project_sends_nothing) {
    FakeTransport transport;
    StaticReporter<1024> reporter(transport, "");
    EXPECT_TRUE(reporter.reportError("x").status == SendStatus::NotConfigured);
    EXPECT_TRUE(transport.requests.empty());
}

TEST(reporter_drops_a_trace_that_does_not_fit_and_sends_the_rest) {
    FakeTransport transport;
    StaticReporter<160> reporter(transport, "p");
    const Frame frames[] = {{"0x400d1234", 0, "loopTask"}, {"0x400d5678", 0, ""}};
    const SendResult result = reporter.send(Report::of(Level::Critical, "panic").withTrace(frames));
    EXPECT_TRUE(result.sent());
    EXPECT_TRUE(result.traceDropped);
    EXPECT_STR_EQ("/api/record_logs", transport.requests[0].path);
}

TEST(reporter_sends_a_fitting_trace_to_the_trace_endpoint) {
    FakeTransport transport;
    StaticReporter<> reporter(transport, "p");
    const Frame frames[] = {{"0x400d1234", 0, "loopTask"}};
    const SendResult result = reporter.send(Report::of(Level::Critical, "panic").withTrace(frames));
    EXPECT_TRUE(result.sent());
    EXPECT_TRUE(!result.traceDropped);
    EXPECT_STR_EQ("/api/record_log_traces", transport.requests[0].path);
}

TEST(reporter_too_small_buffer_sends_nothing) {
    FakeTransport transport;
    char buffer[16];
    Reporter reporter(transport, "p", buffer, sizeof(buffer));
    EXPECT_TRUE(reporter.reportError("does not fit").status == SendStatus::BufferTooSmall);
    EXPECT_TRUE(transport.requests.empty());
}

TEST(reporter_drops_a_report_made_while_sending) {
    FakeTransport transport;
    StaticReporter<1024> reporter(transport, "p");
    SendResult nested;
    transport.onPost = [&] { nested = reporter.reportError("from inside the transport"); };
    EXPECT_TRUE(reporter.reportError("outer").sent());
    EXPECT_TRUE(nested.status == SendStatus::Busy);
    EXPECT_EQ(std::size_t{1}, transport.requests.size());
}
