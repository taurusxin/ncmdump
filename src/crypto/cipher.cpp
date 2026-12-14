#include "cipher.hpp"
#include "aes.h"
#include "base64.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace ncm {
namespace {
constexpr unsigned char sCoreKey[17] = {0x68, 0x7A, 0x48, 0x52, 0x41, 0x6D, 0x73, 0x6F, 0x35,
                                        0x6B, 0x49, 0x6E, 0x62, 0x61, 0x78, 0x57, 0};
constexpr unsigned char sModifyKey[17] = {0x23, 0x31, 0x34, 0x6C, 0x6A, 0x6B, 0x5F, 0x21, 0x5C,
                                          0x5D, 0x26, 0x30, 0x55, 0x3C, 0x27, 0x28, 0};

std::string decrypt(const unsigned char* key, const std::string& input) {
    if (input.empty() || input.size() % 16)
        throw std::runtime_error("Invalid AES block length");
    AES aes(key);
    std::string out(input.size(), 0);
    for (size_t i = 0; i < input.size(); i += 16)
        aes.decrypt(reinterpret_cast<const unsigned char*>(input.data() + i),
                    reinterpret_cast<unsigned char*>(out.data() + i));
    const auto pad = static_cast<unsigned char>(out.back());
    if (!pad || pad > 16 ||
        !std::all_of(out.end() - pad, out.end(), [pad](char c) { return c == pad; }))
        throw std::runtime_error("Invalid AES padding");
    out.resize(out.size() - pad);
    return out;
}

std::string decode64(std::string_view input) {
    if (input.empty() || input.size() % 4)
        throw std::runtime_error("Invalid Base64 length");
    std::string out;
    out.reserve(input.size() / 4 * 3);
    auto end = input.size() - (input.ends_with("==") ? 2 : input.ends_with("=") ? 1 : 0);
    unsigned bits = 0, count = 0;
    for (unsigned char c : input.substr(0, end)) {
        auto value = kDecodingTable[c];
        if (value >= 64)
            throw std::runtime_error("Invalid Base64 character");
        bits = (bits << 6) | value;
        count += 6;
        if (count >= 8) {
            count -= 8;
            out.push_back(static_cast<char>(bits >> count));
        }
    }
    return out;
}
} // namespace

Mask audioMask(std::string encrypted) {
    for (char& c : encrypted)
        c ^= 0x64;
    auto key = decrypt(sCoreKey, encrypted);
    if (key.size() <= 17 || !key.starts_with("neteasecloudmusic"))
        throw std::runtime_error("Missing stream key");
    key.erase(0, 17);
    Mask box{}, mask{};
    std::iota(box.begin(), box.end(), 0);
    unsigned char j = 0;
    for (size_t i = 0; i < box.size(); ++i) {
        j = static_cast<unsigned char>(j + box[i] + static_cast<unsigned char>(key[i % key.size()]));
        std::swap(box[i], box[j]);
    }
    // The NCM keystream repeats every 256 bytes.
    for (size_t i = 0; i < mask.size(); ++i) {
        auto index = (i + 1) % 256;
        auto a = box[index];
        mask[i] = box[(a + box[(a + index) % 256]) % 256];
    }
    return mask;
}

void transform(std::span<char> data, const Mask& mask, size_t offset) {
    for (char& c : data)
        c ^= mask[offset++ % mask.size()];
}

std::string decodeMetadata(std::string encrypted) {
    for (char& c : encrypted)
        c ^= 0x63;
    if (encrypted.size() <= 22)
        throw std::runtime_error("Invalid metadata header");
    auto plain = decrypt(sModifyKey, decode64(std::string_view(encrypted).substr(22)));
    if (!plain.starts_with("music:"))
        throw std::runtime_error("Invalid metadata prefix");
    return plain.substr(6);
}
} // namespace ncm
