#pragma once

// Reads the summary of the core dump that ESP-IDF saved to flash on the last crash, so the crash can
// be reported after the reboot. Requires a "coredump" partition and the core dump to flash in ELF
// format (the Arduino-ESP32 2.x default sdkconfig has both enabled; the partition is the app's job).
#if defined(ARDUINO) && defined(ESP32) && __has_include(<esp_core_dump.h>)
#include <esp_core_dump.h>
#if CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH && CONFIG_ESP_COREDUMP_DATA_FORMAT_ELF
#define BUGCATCHER_HAS_CORE_DUMP 1

#include <bugcatcher/Report.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace bugcatcher {

/// The crashed task's backtrace as frames: file = code address ("0x400d1234"), line = 0, and the
/// task name as the function of the first frame. Resolve the addresses with
/// `xtensa-esp32-elf-addr2line -pfiaC -e firmware.elf <addresses>` against the crashed build.
///
/// Owns all texts the frames point to; keep it alive until the report has been sent.
class CoreDumpTrace {
public:
    static constexpr std::size_t kMaxFrames = 16;

    /// Loads the stored core dump summary. False when there is none (or it is unreadable).
    bool load() noexcept;

    Trace trace() const noexcept { return {frames_, size_}; }
    std::string_view taskName() const noexcept { return {taskName_}; }
    /// The program counter at the exception as "0x...".
    std::string_view programCounter() const noexcept { return {pc_}; }
    /// The backtrace was marked corrupted by the panic handler; the frames may be partial.
    bool corrupted() const noexcept { return corrupted_; }

    /// Erases the stored core dump so the same crash is not reported again after the next reboot.
    static void erase() noexcept;

private:
    static constexpr std::size_t kAddressChars = 11;  // "0x" + 8 hex digits + NUL

    Frame frames_[kMaxFrames]{};
    char addresses_[kMaxFrames][kAddressChars]{};
    char taskName_[17]{};
    char pc_[kAddressChars]{};
    std::size_t size_ = 0;
    bool corrupted_ = false;
};

}  // namespace bugcatcher

#endif
#endif
