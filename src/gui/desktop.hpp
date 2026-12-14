#pragma once
#include <filesystem>
#include <future>
#include <ktui/ktui.hpp>

namespace ncm {
class Desktop {
    enum class Status { pending, success, warning, failure };
    struct Item {
        std::filesystem::path path;
        Status status = Status::pending;
        std::string message = "等待转换";
    };
    ktui::Application& app;
    ktui::Window& window;
    ktui::ListState<Item> files;
    ktui::State<std::string> folder{"与源文件相同"};
    ktui::State<std::string> summary{"尚未添加文件"};
    ktui::State<bool> busy{false}, disabled{true}, empty{true}, customFolder{false};
    ktui::State<float> progress{0.f};
    std::filesystem::path destination;
    std::future<void> worker;

    ktui::FileDialogOptions dialog() const;
    void resetProgress();
    ktui::WidgetPtr content();

  public:
    Desktop(ktui::Application& app, ktui::Window& window);
    void chooseFiles();
    void chooseFolder();
    void useSourceFolder();
    void convert();
    bool running() const { return busy.get(); }
    const std::string& status() const { return summary.get(); }
};
} // namespace ncm
