#pragma once
#include <array>
#include <span>
#include <string>
#include <string_view>
#include <cstddef>

namespace ncm {
using Mask = std::array<unsigned char, 256>;
Mask audioMask(std::string encrypted);
std::string decodeMetadata(std::string encrypted);
void transform(std::span<char> data, const Mask& mask, std::size_t offset);
} // namespace ncm
