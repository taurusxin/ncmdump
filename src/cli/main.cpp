#include "core/converter.hpp"
#include "io/utf8.hpp"
#include "color.h"
#include <cxxopts.hpp>
#include <iostream>

namespace fs = std::filesystem;
using ncm::utf8;

namespace {
void processFile(const fs::path& path, const fs::path& folder, bool removeSource) {
    if (path.extension() != ".ncm")
        return;
    try {
        if (!folder.empty())
            fs::create_directories(folder);
        auto track = ncm::readTrack(path);
        if (!track.metadata)
            std::cout << BOLDYELLOW << "[Warn] " << RESET << "'" << utf8(path)
                      << "' missing metadata\n";
        if (track.cover.empty())
            std::cout << BOLDYELLOW << "[Warn] " << RESET << "'" << utf8(path)
                      << "' missing album image\n";
        auto result = ncm::dump(track, folder, ncm::Output::withTags);
        track.file.close();
        if (removeSource && !fs::remove(path))
            throw std::runtime_error("Cannot remove source");
        std::cout << BOLDGREEN << "[Done] " << RESET << "'" << utf8(path) << "' -> '" << utf8(result)
                  << "'" << (removeSource ? " with removed as required." : "") << '\n';
    } catch (const std::exception& e) {
        std::cerr << BOLDRED << "[Exception] " << RESET << e.what() << " '" << utf8(path) << "'\n";
    }
}

int run(int argc, char** argv) {
    cxxopts::Options options("ncmdump");

    auto add = options.add_options();
    add("h,help", "Print usage");
    add("d,directory", "Process files in a folder (requires folder path)",
        cxxopts::value<std::string>());
    add("r,recursive", "Process files recursively (requires -d option)",
        cxxopts::value<bool>()->default_value("false"));
    add("o,output", "Output folder (default: original file folder)", cxxopts::value<std::string>());
    add("v,version", "Print version information", cxxopts::value<bool>()->default_value("false"));
    add("m,remove", "Remove original file if done", cxxopts::value<bool>()->default_value("false"));
    add("filenames", "Input files", cxxopts::value<std::vector<std::string>>());
    options.positional_help("<files>");

    options.parse_positional({"filenames"});

    options.allow_unrecognised_options();

    cxxopts::ParseResult result;
    try {
        result = options.parse(argc, argv);
    } catch (const std::exception&) {
        std::cout << options.help() << std::endl;
        return 1;
    }

    if (!result.unmatched().empty()) {
        std::cout << options.help() << std::endl;
        return 1;
    }

    if (result.count("help")) {
        std::cout << options.help() << std::endl;
        return 0;
    }

    if (result.count("version")) {
        std::cout << "ncmdump version " << NCMDUMP_VERSION << std::endl;
        return 0;
    }

    if (result.count("directory") == 0 && result.count("filenames") == 0) {
        std::cout << options.help() << std::endl;
        return 1;
    }

    if (result.count("recursive") && result.count("directory") == 0) {
        std::cerr << BOLDRED << "[Error] " << RESET << "-r option requires -d option." << std::endl;
        return 1;
    }

    fs::path output;
    if (result.count("output")) {
        output = ncm::fromUtf8(result["output"].as<std::string>());
        fs::create_directories(output);
    }
    const bool removeSource = result.count("remove") != 0;
    if (result.count("directory")) {
        auto source = ncm::fromUtf8(result["directory"].as<std::string>());
        if (!fs::is_directory(source)) {
            std::cerr << BOLDRED << "[Error] " << RESET << "'" << utf8(source)
                      << "' is not a valid directory.\n";
            return 1;
        }
        auto visit = [&](const auto& entries) {
            for (const auto& entry : entries) {
                if (!entry.is_regular_file())
                    continue;
                auto folder = output;
                if (!output.empty() && result["recursive"].as<bool>())
                    folder /= entry.path().lexically_relative(source).parent_path();
                processFile(entry.path(), folder, removeSource);
            }
        };
        if (result["recursive"].as<bool>())
            visit(fs::recursive_directory_iterator(source));
        else
            visit(fs::directory_iterator(source));
    } else {
        for (const auto& name : result["filenames"].as<std::vector<std::string>>()) {
            auto path = ncm::fromUtf8(name);
            if (!fs::is_regular_file(path)) {
                std::cerr << BOLDRED << "[Error] " << RESET << "'" << name
                          << "' is not a valid file.\n";
                continue;
            }
            processFile(path, output, removeSource);
        }
    }
    return 0;
}
} // namespace

int runCli(int argc, char** argv) try {
    return run(argc, argv);
} catch (const std::exception& e) {
    std::cerr << BOLDRED << "[Error] " << RESET << e.what() << '\n';
    return 1;
}

#ifndef _WIN32
int main(int argc, char** argv) { return runCli(argc, argv); }
#endif
