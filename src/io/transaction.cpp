#include "transaction.hpp"
#include <random>
#include <stdexcept>

namespace ncm {
namespace fs = std::filesystem;
Transaction::Transaction(const fs::path& target) : destination(target) {
    // Reserve a private name on the same filesystem as the final output.
    std::random_device random;
    for (int i = 0; i < 16; ++i) {
        directory = target.parent_path() / (".ncmdump-" + std::to_string(random()));
        temporary = directory / "audio";
        temporary.replace_extension(target.extension());
        if (fs::create_directory(directory))
            return;
    }
    throw std::runtime_error("Cannot reserve temporary output");
}
Transaction::~Transaction() {
    std::error_code ignored;
    fs::remove(temporary, ignored);
    fs::remove(directory, ignored);
}
void Transaction::commit() {
    fs::rename(temporary, destination);
}
} // namespace ncm
