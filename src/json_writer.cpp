#include "media_files_monitor/json_writer.hpp"

#include <iomanip>
#include <sstream>
#include <string_view>

namespace media_files_monitor {
namespace {

std::string escape_json_string(std::string_view value) {
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (ch < 0x20U) {
                    out << "\\u"
                        << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
                        << static_cast<int>(ch)
                        << std::dec << std::nouppercase << std::setfill(' ');
                } else {
                    out << static_cast<char>(ch);
                }
        }
    }
    return out.str();
}

void append_array(std::ostringstream& out,
                  std::string_view key,
                  const std::vector<std::string>& values,
                  bool add_comma) {
    out << "  \"" << key << "\": [";
    if (!values.empty()) {
        out << '\n';
        for (std::size_t index = 0; index < values.size(); ++index) {
            out << "    \"" << escape_json_string(values[index]) << "\"";
            if (index + 1 < values.size()) {
                out << ',';
            }
            out << '\n';
        }
        out << "  ";
    }
    out << ']';
    if (add_comma) {
        out << ',';
    }
    out << '\n';
}

}  // namespace

std::string to_json(const MediaCatalog& catalog) {
    std::ostringstream out;
    out << "{\n";
    append_array(out, "audio", catalog.audio, true);
    append_array(out, "video", catalog.video, true);
    append_array(out, "images", catalog.images, false);
    out << "}\n";
    return out.str();
}

}  // namespace media_files_monitor
