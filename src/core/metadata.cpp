#include "reader.hpp"
#include <nlohmann/json.hpp>
#include <taglib/attachedpictureframe.h>
#include <taglib/flacfile.h>
#include <taglib/id3v2tag.h>
#include <taglib/mpegfile.h>
#include <memory>

namespace ncm {
Metadata parseMetadata(const std::string& text) {
    auto j = nlohmann::json::parse(text);
    Metadata m;
    m.title = j.value("musicName", "");
    m.album = j.value("album", "");
    m.format = j.value("format", "");
    m.bitrate = j.value("bitrate", 0);
    m.duration = j.value("duration", 0);
    if (auto it = j.find("artist"); it != j.end()) {
        if (!it->is_array())
            throw std::runtime_error("Invalid artist list");
        for (const auto& entry : *it) {
            if (entry.empty())
                continue;
            if (!m.artist.empty())
                m.artist += '/';
            m.artist += entry.at(0).get<std::string>();
        }
    }
    return m;
}

namespace {
void save(TagLib::File& file, TagLib::Tag* tag, const Track& track) {
    if (!tag)
        throw std::runtime_error("Missing audio tag");
    if (track.metadata) {
        const auto& m = *track.metadata;
        tag->setTitle({m.title, TagLib::String::UTF8});
        tag->setArtist({m.artist, TagLib::String::UTF8});
        tag->setAlbum({m.album, TagLib::String::UTF8});
    }
    if (!file.save())
        throw std::runtime_error("Cannot save audio tags");
}

template <class Picture> std::unique_ptr<Picture> picture(const std::string& cover) {
    auto p = std::make_unique<Picture>();
    p->setMimeType(cover.starts_with("\x89PNG\r\n\x1a\n") ? "image/png" : "image/jpeg");
    TagLib::ByteVector bytes(cover.data(), static_cast<unsigned>(cover.size()));
    if constexpr (requires { p->setPicture(bytes); })
        p->setPicture(bytes);
    else
        p->setData(bytes);
    return p;
}
} // namespace

void writeTags(const Track& track, const fs::path& path) {
    const bool needsTags = track.metadata || !track.cover.empty();
    if (track.format == Format::mp3) {
        TagLib::MPEG::File file(path.c_str());
        if (!file.isValid() || file.firstFrameOffset() < 0)
            throw std::runtime_error("Invalid MP3");
        if (!needsTags)
            return;
        auto* tag = file.ID3v2Tag(true);
        if (!tag)
            throw std::runtime_error("Cannot create ID3v2 tag");
        if (!track.cover.empty())
            tag->addFrame(picture<TagLib::ID3v2::AttachedPictureFrame>(track.cover).release());
        save(file, tag, track);
    } else {
        TagLib::FLAC::File file(path.c_str());
        if (!file.isValid() || !file.audioProperties() || file.audioProperties()->sampleRate() <= 0)
            throw std::runtime_error("Invalid FLAC");
        if (!needsTags)
            return;
        if (!track.cover.empty()) {
            auto p = picture<TagLib::FLAC::Picture>(track.cover);
            p->setType(TagLib::FLAC::Picture::FrontCover);
            file.addPicture(p.release());
        }
        save(file, file.tag(), track);
    }
}
} // namespace ncm
