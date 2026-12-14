#include "io/utf8.hpp"
#include <windows.h>
#include <iostream>
#include <memory>
#include <vector>

int runCli(int argc, char** argv);

namespace {
struct Console {
    UINT previous = GetConsoleOutputCP();
    Console() { SetConsoleOutputCP(CP_UTF8); }
    ~Console() {
        std::cout.flush();
        if (previous)
            SetConsoleOutputCP(previous);
    }
};
void append(std::vector<std::string>& args, const std::filesystem::path& path) {
    auto name = path.filename().native();
    if (name.find_first_of(L"*?") != std::wstring::npos) {
        WIN32_FIND_DATAW data{};
        auto raw = FindFirstFileW(path.c_str(), &data);
        if (raw != INVALID_HANDLE_VALUE) {
            std::unique_ptr<void, decltype(&FindClose)> handle(raw, FindClose);
            do {
                std::wstring_view match = data.cFileName;
                if (match != L"." && match != L"..")
                    args.push_back(ncm::utf8(path.parent_path() / data.cFileName));
            } while (FindNextFileW(raw, &data));
            return;
        }
    }
    args.push_back(ncm::utf8(path));
}
} // namespace
int wmain(int argc, wchar_t** argv) try {
    Console console;
    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i)
        append(args, argv[i]);
    std::vector<char*> pointers;
    for (auto& arg : args)
        pointers.push_back(arg.data());
    pointers.push_back(nullptr);
    return runCli(static_cast<int>(args.size()), pointers.data());
} catch (const std::exception& e) {
    std::cerr << "[Error] " << e.what() << '\n';
    return 1;
}
