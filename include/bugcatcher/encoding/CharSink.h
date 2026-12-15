#pragma once

#include <cstddef>
#include <string_view>

namespace bugcatcher::encoding {

/// Byte output the encoders write to. Writing never fails loudly: a bounded sink just records that it
/// ran out of room, and the caller checks once at the end.
class CharSink {
public:
    virtual ~CharSink() = default;

    virtual void put(char c) noexcept = 0;

    void write(std::string_view text) noexcept {
        for (const char c : text) {
            put(c);
        }
    }

protected:
    CharSink() = default;
    CharSink(const CharSink&) = default;
    CharSink& operator=(const CharSink&) = default;
};

/// Writes into a caller owned, fixed-capacity buffer. Never allocates; on overflow it keeps the bytes
/// that fit and reports overflowed().
class FixedBuffer final : public CharSink {
public:
    FixedBuffer(char* data, std::size_t capacity) noexcept : data_(data), capacity_(data ? capacity : 0) {}

    void put(char c) noexcept override {
        if (size_ < capacity_) {
            data_[size_++] = c;
        } else {
            overflowed_ = true;
        }
    }

    bool overflowed() const noexcept { return overflowed_; }
    std::string_view view() const noexcept { return {data_, size_}; }

private:
    char* data_;
    std::size_t capacity_;
    std::size_t size_ = 0;
    bool overflowed_ = false;
};

/// Escapes everything put into it for use inside a JSON string literal (RFC 8259) and forwards it.
/// Input is expected to be valid UTF-8 already (see Utf8.h); bytes >= 0x80 pass through unchanged.
class JsonStringEscaper final : public CharSink {
public:
    explicit JsonStringEscaper(CharSink& out) noexcept : out_(out) {}

    void put(char c) noexcept override;

private:
    CharSink& out_;
};

}  // namespace bugcatcher::encoding
