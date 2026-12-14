#include "converter.hpp"
#include "io/transaction.hpp"
#include <algorithm>

namespace ncm {
fs::path outputPath(const Track& track, const fs::path& folder) {
    auto target = folder.empty() ? track.source : folder / track.source.filename();
    target.replace_extension(track.format == Format::mp3 ? ".mp3" : ".flac");
    return target;
}

fs::path dump(Track& track, const fs::path& folder, Output mode) {
    auto target = outputPath(track, folder);
    if (fs::exists(target) && fs::equivalent(target, track.source))
        throw std::runtime_error("Output would overwrite input");
    Transaction output(target);
    track.file.clear();
    track.file.seekg(track.start);
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open(output.path(), std::ios::binary);
    std::array<char, 32768> buffer;
    for (std::streamoff offset = 0; offset < track.size;) {
        auto count = std::min<std::streamoff>(buffer.size(), track.size - offset);
        track.file.read(buffer.data(), count);
        transform(std::span(buffer).first(static_cast<size_t>(count)), track.mask, offset);
        out.write(buffer.data(), count);
        offset += count;
    }
    out.close();
    if (mode == Output::withTags)
        writeTags(track, output.path());
    output.commit();
    return target;
}

void fixMetadata(const Track& track, const fs::path& audio) {
    if (!track.metadata && track.cover.empty())
        return;
    Transaction output(audio);
    fs::copy_file(audio, output.path());
    writeTags(track, output.path());
    output.commit();
}
} // namespace ncm
