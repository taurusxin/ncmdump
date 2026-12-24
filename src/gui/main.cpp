#include "desktop.hpp"

int main() {
    ktui::Application app;
    app.set_theme(ktui::Theme::light());
    ktui::WindowDesc desc;
    desc.title = "ncmdump  v" NCMDUMP_VERSION;
    desc.size = {720, 510};
    desc.min_size = {520, 380};
    auto window = app.create_window(desc);
    if (!window)
        return 1;
#ifdef __APPLE__
    // KerneTile's macOS wallpaper worker can repaint off the main thread.
    // Disable Mica before Desktop calls Window::set_content for the first frame.
    window->set_backdrop(ktui::WindowBackdrop::None);
#endif
    window->titlebar().set_icon_text("♫");
    ncm::Desktop desktop(app, *window);
    window->show();
    return app.run();
}
