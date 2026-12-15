#pragma once

#include <bugcatcher/Report.h>

#include <cstddef>
#include <string_view>

namespace bugcatcher::encoding {

/// API paths of the two ingest resources (API Platform, POST, application/json, 201 on success).
constexpr std::string_view kRecordLogsPath = "/api/record_logs";
constexpr std::string_view kRecordLogTracesPath = "/api/record_log_traces";

/// Message sent instead of an empty one: the server rejects a blank message (422), and an empty
/// report is still worth knowing about.
constexpr std::string_view kEmptyMessagePlaceholder = "(empty message)";

/// A ready request: the path and the JSON body (a view into the caller's buffer).
struct EncodedRequest {
    std::string_view path;
    std::string_view body;

    /// False when the buffer was too small; nothing should be sent then.
    bool ok() const noexcept { return !body.empty(); }
};

enum class TraceMode : unsigned char { Include, Omit };

/// Encodes `report` as the JSON body of POST /api/record_logs, or /api/record_log_traces when it has
/// a trace and `traceMode` is Include. Key order matches the PHP reporter:
///
///     {"message":"...","level":500,"projectCode":"...","requestUri":"...","code":"...","stackTrace":"..."}
///
/// `code` is present only when set, `stackTrace` only on the trace endpoint. Texts are sanitized to
/// valid UTF-8, cut to the server limits (Limits.h) and JSON escaped. `report.projectCode` is used
/// as is; filling in a default is the Reporter's job.
///
/// Never allocates; returns a request with an empty body when `capacity` is not enough.
EncodedRequest encodeReport(const Report& report, char* buffer, std::size_t capacity,
                            TraceMode traceMode = TraceMode::Include) noexcept;

}  // namespace bugcatcher::encoding
