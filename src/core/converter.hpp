#pragma once
#include "reader.hpp"

namespace ncm {
enum class Output { audioOnly, withTags };
fs::path outputPath(const Track& track, const fs::path& folder);
fs::path dump(Track& track, const fs::path& folder, Output mode);
void fixMetadata(const Track& track, const fs::path& audio);
} // namespace ncm
