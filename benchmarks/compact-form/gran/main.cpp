#include <gran/app/application.hpp>
#include <array>
#include <string>

int main(int argc, char** argv) {
    gran::AppOptions options;
    options.backend = gran::rhi::BackendKind::D3D12;
    gran::Application app(options);
    if (argc == 2 && std::string(argv[1]) == "--empty") {
        app.loadFile("empty.xml");
        return app.run();
    }
    app.loadFile("form.xml");
    std::array<gran::ui::Node*, 8> bars{};
    for (unsigned i = 0; i < bars.size(); ++i) {
        bars[i] = app.find("bar" + std::to_string(i));
        if (!bars[i]) return 1;
    }
    unsigned tick = 0;
    app.setInterval(0.05, [&] {
        tick = (tick + 1) % 101;
        for (unsigned i = 0; i < bars.size(); ++i) {
            app.setValue(*bars[i], static_cast<float>((tick + i * 11 + 10) % 101));
        }
    });
    return app.run();
}
