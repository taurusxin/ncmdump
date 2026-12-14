#include <ncmdump/libncmdump.h>
#include <filesystem>
#include <memory>
#include <iostream>

namespace fs = std::filesystem;
int main(int argc, char** argv) {
    if (argc != 2 || CreateNeteaseCrypt(nullptr) || CreateNeteaseCrypt("missing.ncm") ||
        !Dump(nullptr, ""))
        return 1;
    FixMetadata(nullptr);
    DestroyNeteaseCrypt(nullptr);
    auto input = fs::path(u8"测试 🎵.ncm");
    auto output = fs::path(u8"测试 🎵.flac");
    fs::copy_file(argv[1], input, fs::copy_options::overwrite_existing);
    auto name = input.u8string();
    std::unique_ptr<NeteaseCrypt, decltype(&DestroyNeteaseCrypt)> handle(
        CreateNeteaseCrypt(reinterpret_cast<const char*>(name.c_str())), DestroyNeteaseCrypt);
    if (!handle || !Dump(handle.get(), nullptr) || Dump(handle.get(), "") || !fs::exists(output))
        return 2;
    auto before = fs::file_size(output);
    FixMetadata(handle.get());
    if (fs::file_size(output) <= before)
        return 3;
    handle.reset();
    fs::remove(input);
    fs::remove(output);
}
