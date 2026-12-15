#pragma once

#include <bugcatcher/Report.h>
#include <bugcatcher/encoding/CharSink.h>

namespace bugcatcher::encoding {

/// Writes a trace in the one format Bug Catcher stores and renders for `stackTrace`: PHP serialize()
/// of a list of `Kregel\ExceptionProbe\Codeframe` objects (server: StackTraceParser::parse(), which
/// unserializes with allowed_classes = [Codeframe]). Example of one frame:
///
///     a:1:{i:0;O:31:"Kregel\ExceptionProbe\Codeframe":4:{s:4:"file";s:10:"0x400d1234";
///          s:4:"line";i:0;s:5:"frame";s:8:"loopTask";s:4:"code";a:0:{}}}
///
/// `code` (source lines around the frame) is always empty: a client without the sources has none.
/// Texts are sanitized and cut to limits::kFrameFileBytes / kFrameFunctionBytes, at most
/// limits::kTraceFrames frames are written. The output is raw (not JSON escaped).
void serializeTrace(const Trace& trace, CharSink& out) noexcept;

}  // namespace bugcatcher::encoding
