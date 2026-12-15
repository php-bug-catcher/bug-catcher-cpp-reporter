#pragma once

#include <cstddef>

namespace bugcatcher::limits {

// Server side limits of the ingest API (bug-catcher-bundle, src/Entity/Record.php and RecordLog.php).
// The server counts characters, the reporter cuts on bytes at a UTF-8 boundary: a byte limit can never
// let more characters through, and RecordLog::setMessage() itself cuts the message to 750 bytes.

/// `message`: required, at most 750 characters.
constexpr std::size_t kMessageBytes = 750;
/// `requestUri`: optional, at most 1500 characters.
constexpr std::size_t kRequestUriBytes = 1500;
/// `projectCode`: required, 1 to 50 characters; it must name an existing project (else 404).
constexpr std::size_t kProjectCodeBytes = 50;
/// `code`: optional short label shown as a chip in the log list, at most 15 characters.
constexpr std::size_t kCodeBytes = 15;

// Stack trace limits are the reporter's own: the server stores the trace in a TEXT column (64 KB) and
// these keep a trace well inside both that and an embedded request buffer.

/// Frames beyond this count are dropped.
constexpr std::size_t kTraceFrames = 32;
/// Longest file (or address) text of one frame.
constexpr std::size_t kFrameFileBytes = 200;
/// Longest function text of one frame.
constexpr std::size_t kFrameFunctionBytes = 200;

}  // namespace bugcatcher::limits
