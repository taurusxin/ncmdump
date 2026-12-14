#include "reader.hpp"
#include <cstdint>
#include <stdexcept>

namespace ncm {
namespace {
class Reader {
    std::ifstream& file;
    std::streamoff remaining;

  public:
    explicit Reader(std::ifstream& stream) : file(stream), remaining(stream.tellg()) { file.seekg(0); }
    std::string bytes(std::uint32_t n) {
        if (n > remaining || n > 64 * 1024 * 1024)
            throw std::runtime_error("Truncated or oversized NCM field");
        std::string result(n, 0);
        file.read(result.data(), n);
        remaining -= n;
        return result;
    }
    std::uint32_t littleEndian32() {
        auto b = bytes(4);
        std::uint32_t result = 0;
        for (int i = 3; i >= 0; --i)
            result = (result << 8) | static_cast<unsigned char>(b[i]);
        return result;
    }
    void skip(std::uint32_t n) {
        if (n > remaining)
            throw std::runtime_error("Truncated NCM frame");
        file.seekg(n, std::ios::cur);
        remaining -= n;
    }
};
} // namespace

Track readTrack(const fs::path& path) {
    Track t;
    t.source = path;
    t.file.exceptions(std::ios::badbit | std::ios::failbit);
    t.file.open(path, std::ios::binary | std::ios::ate);
    const std::streamoff end = t.file.tellg();
    Reader r(t.file);
    if (r.bytes(8) != "CTENFDAM")
        throw std::runtime_error("Not netease protected file");
    r.skip(2);
    t.mask = audioMask(r.bytes(r.littleEndian32()));
    if (auto length = r.littleEndian32())
        t.metadata = parseMetadata(decodeMetadata(r.bytes(length)));
    r.skip(5);
    auto frame = r.littleEndian32();
    auto length = r.littleEndian32();
    if (length > frame)
        throw std::runtime_error("Invalid cover size");
    t.cover = r.bytes(length);
    r.skip(frame - length);
    t.start = t.file.tellg();
    t.size = end - t.start;
    auto header = r.bytes(4);
    transform(header, t.mask, 0);
    if (header == "fLaC")
        t.format = Format::flac;
    else if (header.starts_with("ID3") ||
             (static_cast<unsigned char>(header[0]) == 0xff && (header[1] & 0xe0) == 0xe0))
        t.format = Format::mp3;
    else
        throw std::runtime_error("Unsupported audio format");
    return t;
}
} // namespace ncm
