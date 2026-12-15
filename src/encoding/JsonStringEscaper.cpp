#include <bugcatcher/encoding/CharSink.h>

namespace bugcatcher::encoding {

void JsonStringEscaper::put(char c) noexcept {
    switch (c) {
        case '"':
            out_.write("\\\"");
            return;
        case '\\':
            out_.write("\\\\");
            return;
        case '\b':
            out_.write("\\b");
            return;
        case '\f':
            out_.write("\\f");
            return;
        case '\n':
            out_.write("\\n");
            return;
        case '\r':
            out_.write("\\r");
            return;
        case '\t':
            out_.write("\\t");
            return;
        default:
            break;
    }
    const auto byte = static_cast<unsigned char>(c);
    if (byte < 0x20) {
        static constexpr char kHex[] = "0123456789abcdef";
        out_.write("\\u00");
        out_.put(kHex[byte >> 4]);
        out_.put(kHex[byte & 0x0F]);
        return;
    }
    out_.put(c);
}

}  // namespace bugcatcher::encoding
