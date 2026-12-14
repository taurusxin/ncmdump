#include "desktop.hpp"
#include "core/converter.hpp"
#include "io/utf8.hpp"
#include <set>

namespace ncm {
Desktop::Desktop(ktui::Application& app, ktui::Window& window) : app(app), window(window) {
    window.set_content(content());
    window.on_close([this] {
        if (running())
            summary.set("正在写入文件，请在转换结束后关闭窗口");
        return !running();
    });
}

ktui::FileDialogOptions Desktop::dialog() const {
    ktui::FileDialogOptions options;
    if (auto* native = window.platform_window())
        options.owner_window_handle = native->get_native_handle();
    return options;
}

void Desktop::resetProgress() {
    progress.set(0);
    disabled.set(files.empty());
    empty.set(files.empty());
    summary.set(files.empty() ? "尚未添加文件" : "已添加 " + std::to_string(files.size()) + " 个文件");
    for (size_t i = 0; i < files.size(); ++i)
        files.set(i, {files[i].path});
}

void Desktop::chooseFiles() {
    if (running())
        return;
    auto options = dialog();
    options.title = "添加 NCM 文件";
    options.kind = ktui::FileDialogKind::OpenMultipleFiles;
    options.filters = {{"网易云音乐", "*.ncm;*.NCM"}};
    ktui::FileDialog::open_file(options, [this](const ktui::FileDialogResult& result) {
        if (!result.accepted)
            return;
        std::set<fs::path> seen;
        for (size_t i = 0; i < files.size(); ++i)
            seen.insert(files[i].path);
        const auto before = files.size();
        for (const auto& name : result.paths) {
            auto path = fromUtf8(name);
            auto ext = utf8(path.extension());
            if (ext.size() == 4 && (ext[1] == 'n' || ext[1] == 'N') &&
                (ext[2] == 'c' || ext[2] == 'C') && (ext[3] == 'm' || ext[3] == 'M') &&
                seen.insert(path).second)
                files.push_back({path});
        }
        if (files.size() == before)
            summary.set("没有新的 NCM 文件");
        else
            resetProgress();
    });
}

void Desktop::chooseFolder() {
    if (running())
        return;
    auto options = dialog();
    options.title = "选择导出目录";
    options.default_dir = utf8(destination);
    ktui::FileDialog::select_folder(options, [this](const ktui::FileDialogResult& result) {
        if (!result.accepted || result.paths.empty())
            return;
        destination = fromUtf8(result.first_path());
        folder.set(result.first_path());
        customFolder.set(true);
        resetProgress();
    });
}

void Desktop::useSourceFolder() {
    if (running())
        return;
    destination.clear();
    folder.set("与源文件相同");
    customFolder.set(false);
    resetProgress();
}

void Desktop::convert() {
    if (running() || files.empty())
        return;
    std::vector<fs::path> inputs;
    for (size_t i = 0; i < files.size(); ++i)
        inputs.push_back(files[i].path);
    resetProgress();
    busy.set(true);
    disabled.set(true);
    summary.set("正在转换  0 / " + std::to_string(inputs.size()));
    // Only the dispatcher updates KTUI state. Closing waits for the active batch.
    worker = std::async(std::launch::async, [this, inputs = std::move(inputs), output = destination] {
        size_t done = 0, skipped = 0;
        for (size_t i = 0; i < inputs.size(); ++i) {
            Item item{inputs[i]};
            try {
                auto track = readTrack(inputs[i]);
                if (fs::exists(outputPath(track, output))) {
                    ++skipped;
                    item.status = Status::warning;
                    item.message = "已跳过 · 文件已存在";
                } else {
                    dump(track, output, Output::withTags);
                    ++done;
                    item.status = Status::success;
                    item.message = track.format == Format::mp3 ? "已导出 MP3" : "已导出 FLAC";
                    if (!track.metadata || track.cover.empty()) {
                        item.status = Status::warning;
                        item.message += !track.metadata && track.cover.empty() ? " · 缺标签和封面"
                                        : !track.metadata                      ? " · 缺标签"
                                                                               : " · 缺封面";
                    }
                }
            } catch (const std::exception& e) {
                item.status = Status::failure;
                item.message = std::string("失败 · ") + e.what();
            }
            app.dispatcher().post_task([this, i, done, skipped, item = std::move(item)] {
                const auto total = files.size();
                files.set(i, item);
                progress.set(static_cast<float>(i + 1) / total);
                if (i + 1 < total) {
                    summary.set("正在转换  " + std::to_string(i + 1) + " / " + std::to_string(total));
                    return;
                }
                summary.set("成功 " + std::to_string(done) + "   跳过 " + std::to_string(skipped) +
                            "   失败 " + std::to_string(total - done - skipped));
                busy.set(false);
                disabled.set(false);
            });
        }
    });
}

ktui::WidgetPtr Desktop::content() {
    using namespace ktui;
    const Color muted{.32f, .36f, .42f, 1.f};
    auto row = [this, muted](size_t i, const Item& item) -> WidgetPtr {
        Color ink = muted, fill = Color::transparent();
        switch (item.status) {
        case Status::success:
            ink = {.02f, .40f, .22f, 1};
            fill = {.86f, .97f, .90f, 1};
            break;
        case Status::warning:
            ink = {.57f, .30f, .02f, 1};
            fill = {1, .94f, .78f, 1};
            break;
        case Status::failure:
            ink = {.72f, .10f, .13f, 1};
            fill = {1, .88f, .89f, 1};
            break;
        case Status::pending:
            break;
        }
        return Box(HStack{Expanded{VStack{Text(utf8(item.path.filename()))
                                              .font_weight(FontWeight::SemiBold)
                                              .overflow(TextOverflow::Ellipsis),
                                          Text(utf8(item.path.parent_path()))
                                              .font_size(12)
                                              .color(muted)
                                              .overflow(TextOverflow::Ellipsis)}
                                       .spacing(3)
                                       .align_items(AlignItems::Stretch)},
                          Box{Text(item.message)
                                  .font_size(13)
                                  .overflow(TextOverflow::Ellipsis)
                                  .font_weight(FontWeight::SemiBold)
                                  .color(ink)}
                              .background_color(fill)
                              .corner_radius(6)
                              .padding(5, 9)
                              .max_width(195),
                          Button("移除")
                              .variant(ButtonVariant::Subtle)
                              .size(ButtonSize::Compact)
                              .bind(&RenderButton::set_disabled, busy)
                              .on_click([this, i] {
                                  app.dispatcher().post_task([this, i] {
                                      if (!running() && i < files.size()) {
                                          files.erase(i);
                                          resetProgress();
                                      }
                                  });
                              })}
                       .align_items(AlignItems::Center)
                       .spacing(10))
            .padding(6, 12);
    };
    return VStack{
        HStack{Text("ncmdump").font_size(23).font_weight(FontWeight::SemiBold), Spacer(),
               Button("清空")
                   .variant(ButtonVariant::Subtle)
                   .bind(&RenderButton::set_disabled, disabled)
                   .on_click([this] {
                       files.clear();
                       resetProgress();
                   }),
               Button("添加文件").bind(&RenderButton::set_disabled, busy).on_click([this] {
                   chooseFiles();
               })}
            .align_items(AlignItems::Center)
            .spacing(10),
        Expanded{
            ZStack{VirtualList(0).item_height(58).bind_items(files, row),
                   Visibility(Center(VStack{
                                  Text("♫").font_size(32).color(Color{.08f, .39f, .66f, 1}),
                                  Text("选择一个或多个 NCM 文件").font_weight(FontWeight::SemiBold),
                                  Text("自动识别并导出 MP3 或 FLAC").font_size(13).color(muted),
                                  Button("浏览文件").variant(ButtonVariant::Accent).on_click([this] {
                                      chooseFiles();
                                  })}.align_items(AlignItems::Center)
                                         .spacing(9)))
                       .bind(&RenderVisibility::set_visible, empty)}
                .fit(StackFit::Expand)},
        HStack{Text("导出目录").font_weight(FontWeight::SemiBold),
               Expanded{Text()
                            .bind(&RenderText::set_text, folder)
                            .color(muted)
                            .overflow(TextOverflow::Ellipsis)},
               Visibility(Button("与源文件相同")
                              .variant(ButtonVariant::Subtle)
                              .bind(&RenderButton::set_disabled, busy)
                              .on_click([this] { useSourceFolder(); }))
                   .bind(&RenderVisibility::set_visible, customFolder),
               Button("选择目录").bind(&RenderButton::set_disabled, busy).on_click([this] {
                   chooseFolder();
               })}
            .align_items(AlignItems::Center)
            .spacing(14),
        ProgressBar(0.f).bind(progress,
                              [](RenderProgressBar& bar, float v) { bar.set_value(v, true); }),
        HStack{Expanded{
                   VStack{Text().bind(&RenderText::set_text, summary).font_weight(FontWeight::SemiBold),
                          Text("保留源文件，自动跳过已有的同名音频").font_size(12).color(muted)}
                       .spacing(4)},
               Button("开始转换")
                   .variant(ButtonVariant::Accent)
                   .padding(10, 24)
                   .bind(&RenderButton::set_disabled, disabled)
                   .on_click([this] { convert(); })}
            .align_items(AlignItems::Center)
            .spacing(12)}
        .align_items(AlignItems::Stretch)
        .spacing(18)
        .padding(22, 26);
}
} // namespace ncm
