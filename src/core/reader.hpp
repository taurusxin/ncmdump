#pragma once
#include "crypto/cipher.hpp"
#include <filesystem>
#include <fstream>
#include <optional>

namespace ncm {
namespace fs = std::filesystem;
struct Metadata {
    std::string title, artist, album, format;
    int bitrate{}, duration{};
};
enum class Format { mp3, flac };
struct Track {
    fs::path source;
    std::ifstream file;
    std::streamoff start{}, size{};
    Mask mask{};
    Format format{};
    std::optional<Metadata> metadata;
    std::string cover;
};
Track readTrack(const fs::path& path);
Metadata parseMetadata(const std::string& text);
void writeTags(const Track& track, const fs::path& path);
} // namespace ncm
