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
    window->titlebar().set_icon_text("♫");
    ncm::Desktop desktop(app, *window);
    window->show();
    return app.run();
}
