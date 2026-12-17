#include <SynoraEngine/core/Application.h>

int main() {
    auto &app = SYN::Application::get();

    // TODO: Add Editor Layer

    app.init();
    app.run();
    app.shutdown();
}
