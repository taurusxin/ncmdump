#include "core/converter.hpp"
#include "io/transaction.hpp"
#include <taglib/flacfile.h>
#include <taglib/mpegfile.h>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
void check(bool passed, const char* reason) {
    if (!passed)
        throw std::runtime_error(reason);
}
template <class F> void fails(F f) {
    try {
        f();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error("Expected failure");
}
std::string read(const fs::path& path) {
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}
void write(const fs::path& path, const std::string& data) {
    std::ofstream stream(path, std::ios::binary);
    stream.exceptions(std::ios::badbit | std::ios::failbit);
    stream.write(data.data(), data.size());
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "fixture required");
    auto meta = ncm::parseMetadata(R"({"artist":[["A",1],["B",2]]})");
    check(meta.artist == "A/B", "artist order");
    fails([] { ncm::parseMetadata("{"); });
    fails([] { ncm::audioMask("short"); });
    fails([] { ncm::decodeMetadata(std::string(26, 'x')); });

    const auto bytes = read(argv[1]);
    auto sample = ncm::readTrack(argv[1]);
    check(sample.metadata && sample.metadata->title == "贝贝" && sample.metadata->artist == "李荣浩" &&
              sample.metadata->album == "耳朵",
          "sample metadata");
    check(sample.size == 155727 && sample.cover.size() == 318181, "sample payload");
    auto input = fs::path("sample.ncm");
    auto target = fs::path("sample.flac");
    // These offsets belong to the pinned test/test.ncm fixture.
    for (int flags = 0; flags < 4; ++flags) {
        auto data = bytes;
        if (flags & 1)
            data.replace(701, 8 + 318181, 8, '\0');
        if (flags & 2)
            data.replace(158, 701 - 5 - 158, 4, '\0');
        write(input, data);
        auto track = ncm::readTrack(input);
        check(track.cover.empty() == bool(flags & 1) && track.metadata.has_value() == !(flags & 2),
              "optional fields");
        ncm::dump(track, {}, ncm::Output::withTags);
        TagLib::FLAC::File file(target.c_str());
        check(file.isValid(), "invalid output");
        if (!(flags & 1))
            check(!file.pictureList().isEmpty(), "missing cover");
        if (!(flags & 2))
            check(file.tag()->title().to8Bit(true) == "贝贝", "missing title");
    }

    // Synthetic MPEG-1 Layer III frames (128 kbps, 44.1 kHz) across a block boundary.
    std::string audio;
    for (int i = 0; i < 90; ++i) {
        audio.append("\xff\xfb\x90\x00", 4);
        audio.append(413, '\0');
    }
    auto encrypted = audio;
    ncm::transform(encrypted, sample.mask, 0);
    write(input, bytes.substr(0, sample.start) + encrypted);
    {
        auto track = ncm::readTrack(input);
        auto mp3 = ncm::dump(track, {}, ncm::Output::audioOnly);
        check(mp3.extension() == ".mp3" && read(mp3) == audio, "MPEG stream mismatch");
        ncm::fixMetadata(track, mp3);
        TagLib::MPEG::File file(mp3.c_str());
        check(file.isValid() && file.tag()->artist().to8Bit(true) == "李荣浩", "MP3 tags");
    }
    fs::remove("sample.mp3");
    auto corrupt = bytes;
    corrupt.replace(705, 4, 4, '\xff');
    for (const auto& data : {std::string("bad"), bytes.substr(0, 13), bytes.substr(0, 720), corrupt}) {
        write(input, data);
        fails([&] { ncm::readTrack(input); });
    }
    write(input, bytes);
    {
        auto track = ncm::readTrack(input);
        ncm::dump(track, {}, ncm::Output::audioOnly);
        check(fs::file_size(target) == track.size, "raw audio size");
        auto raw = read(target);
        // Fail between creating the temporary file and committing it.
        track.size++;
        fails([&] { ncm::dump(track, {}, ncm::Output::withTags); });
        check(read(target) == raw, "failed read overwrote audio");
        write(target, "existing");
        fails([&] { ncm::fixMetadata(track, target); });
        check(read(target) == "existing", "failed tags overwrote audio");
    }
    for (const auto& entry : fs::directory_iterator("."))
        check(!entry.path().filename().string().starts_with(".ncmdump-"), "temporary file leaked");
    fs::remove(input);
    fs::remove(target);
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
