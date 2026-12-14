#pragma once
#include <filesystem>
#include <string>
#include <string_view>

namespace ncm {
inline std::filesystem::path fromUtf8(std::string_view text) {
    std::u8string u8(text.begin(), text.end());
    return std::filesystem::path(u8);
}
inline std::string utf8(const std::filesystem::path& path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}
} // namespace ncm
