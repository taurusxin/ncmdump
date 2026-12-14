#include "gui/desktop.hpp"
#include "io/utf8.hpp"
#include <fstream>
#include <iostream>
#include <chrono>
#include <thread>

int main(int argc, char** argv) {
    if (argc != 2)
        return 1;
    namespace fs = std::filesystem;
    auto work = fs::absolute("gui-test");
    fs::create_directories(work / "output");
    auto input = work / u8"测试 🎵.ncm";
    auto output = work / "output" / u8"测试 🎵.flac";
    fs::copy_file(argv[1], input, fs::copy_options::overwrite_existing);
    std::ofstream(work / "bad.ncm") << "broken";
    fs::remove(output);
    ktui::Application app(ktui::create_platform_backend(true));
    auto window = app.create_window();
    if (!window)
        return 2;
    ncm::Desktop desktop(app, *window);
    window->show();
    ktui::FileDialog::set_mock_handler([&](const ktui::FileDialogOptions& options) {
        ktui::FileDialogResult r;
        r.accepted = true;
        if (options.kind == ktui::FileDialogKind::OpenMultipleFiles)
            r.paths = {ncm::utf8(input), ncm::utf8(input), ncm::utf8(work / "bad.ncm"),
                       "not-a-track.txt"};
        else if (options.kind == ktui::FileDialogKind::SelectFolder)
            r.paths = {ncm::utf8(work / "output")};
        return r;
    });
    desktop.chooseFiles();
    desktop.chooseFolder();
    ktui::FileDialog::clear_mock_handler();
    for (int pass = 0; pass < 3; ++pass) {
        if (pass == 2) {
            output = work / output.filename();
            fs::remove(output);
            desktop.useSourceFolder();
        }
        desktop.convert();
        while (desktop.running()) {
            app.pump_events(false);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        std::cout << desktop.status() << '\n';
        if (desktop.status() != (pass == 1 ? "成功 0   跳过 1   失败 1" : "成功 1   跳过 0   失败 1"))
            return 3;
        if (!fs::exists(input) || !fs::exists(output))
            return 4;
    }
    return 0;
}
