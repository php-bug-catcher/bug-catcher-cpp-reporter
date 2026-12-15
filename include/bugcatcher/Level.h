#pragma once

#include <cstdint>

namespace bugcatcher {

/// Severity of a report, using the Monolog (RFC 5424 based) numeric scale that Bug Catcher stores.
/// The server keeps the number as is and filters on it ("level >= minLevel"), so the values matter.
enum class Level : std::uint16_t {
    Debug = 100,
    Info = 200,
    Notice = 250,
    Warning = 300,
    Error = 400,
    Critical = 500,  ///< What the PHP reporters send for exceptions.
    Alert = 550,
    Emergency = 600,
};

/// The number sent as the `level` field.
constexpr std::uint16_t levelCode(Level level) noexcept { return static_cast<std::uint16_t>(level); }

}  // namespace bugcatcher
