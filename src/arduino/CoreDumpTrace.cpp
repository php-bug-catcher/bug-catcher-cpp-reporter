#include <bugcatcher/arduino/CoreDumpTrace.h>

#if defined(BUGCATCHER_HAS_CORE_DUMP)

#include <cstdio>
#include <cstring>

namespace bugcatcher {

namespace {

void formatAddress(std::uint32_t address, char* out, std::size_t size) noexcept {
    std::snprintf(out, size, "0x%08x", static_cast<unsigned>(address));
}

}  // namespace

bool CoreDumpTrace::load() noexcept {
    size_ = 0;
    if (esp_core_dump_image_check() != ESP_OK) {
        return false;
    }
    esp_core_dump_summary_t summary{};
    if (esp_core_dump_get_summary(&summary) != ESP_OK) {
        return false;
    }

    std::strncpy(taskName_, summary.exc_task, sizeof(taskName_) - 1);
    taskName_[sizeof(taskName_) - 1] = '\0';
    formatAddress(summary.exc_pc, pc_, sizeof(pc_));
    corrupted_ = summary.exc_bt_info.corrupted;

    const std::size_t depth = summary.exc_bt_info.depth < kMaxFrames ? summary.exc_bt_info.depth : kMaxFrames;
    for (std::size_t i = 0; i < depth; ++i) {
        formatAddress(summary.exc_bt_info.bt[i], addresses_[i], kAddressChars);
        frames_[i] = Frame{addresses_[i], 0, i == 0 ? std::string_view(taskName_) : std::string_view()};
    }
    size_ = depth;
    return true;
}

void CoreDumpTrace::erase() noexcept { esp_core_dump_image_erase(); }

}  // namespace bugcatcher

#endif
