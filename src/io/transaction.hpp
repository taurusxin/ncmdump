#pragma once
#include <filesystem>
namespace ncm {
class Transaction {
    std::filesystem::path destination, directory, temporary;

  public:
    explicit Transaction(const std::filesystem::path& target);
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    ~Transaction();
    const auto& path() const noexcept { return temporary; }
    void commit();
};
} // namespace ncm
