#include <GLFW/glfw3.h>

#include <SynoraEngine/core/Application.h>
#include <SynoraEngine/gfx/gl/GL.h>

#include <cassert>
#include <imgui.h>
#include <vector>

static std::vector<int> execution;
static SYN::LayerHandle layerA;
static SYN::LayerHandle layerB;
static SYN::LayerHandle layerD;

template <int Id> struct OrderedLayer : SYN::ILayer {
    void onAttach() override { execution.push_back(Id); }
};

struct ResultsLayer : SYN::ILayer {
    void onRender() override {
        auto &app = SYN::Application::get();
        auto &ctx = app.getEngineContext();

        auto renderer =
            dynamic_cast<SYN::gfx::gl::Renderer *>(ctx.renderer.get());

        SYN::DrawOptions options;
        renderer->beginFrame({});
        renderer->draw(options);
        renderer->endFrame();
    }

    void onUIRender() override {
        auto &app = SYN::Application::get();

        if (ImGui::Begin("Layer ordering test")) {
            ImGui::TextUnformatted("Attach callback order:");
            for (int id : execution)
                ImGui::Text("Layer %d", id);
            const bool complete = execution == std::vector<int>{3, 1, 2, 4};
            ImGui::Text("Result: %s",
                        complete ? "PASS" : "Waiting for updates...");
            if (ImGui::Button("Attempt to remove Layer 1"))
                app.removeLayer(layerA);
            if (ImGui::Button("Queue removal of Layers 2, 4, and 1")) {
                app.removeLayer(layerB);
                app.removeLayer(layerD);
                app.removeLayer(layerA);
            }
            ImGui::Text("Layer 1 active: %s",
                        app.getLayer<OrderedLayer<1>>(layerA) ? "yes" : "no");
            ImGui::Text("Layer 2 active: %s",
                        app.getLayer<OrderedLayer<2>>(layerB) ? "yes" : "no");
            ImGui::Text("Layer 4 active: %s",
                        app.getLayer<OrderedLayer<4>>(layerD) ? "yes" : "no");
            ImGui::TextUnformatted("Close the window to finish the test.");
        }
        ImGui::End();
    }
};

int main() {
    auto &app = SYN::Application::get();

    // Initialize the OpenGL path, which creates and configures the ImGui
    // context.
    app.getEngineContext().windowConfig =
        SYN::WindowConfig{"Test", 800, 800, SYN::OpenGLConfig{4, 5}};
    app.init();

    const auto a = app.addLayer<OrderedLayer<1>>();
    const auto b = app.addLayer<OrderedLayer<2>>();
    const auto c = app.addLayer<OrderedLayer<3>>();
    const auto d = app.addLayer<OrderedLayer<4>>();
    const auto results = app.addLayer<ResultsLayer>();
    assert(a && b && c && d && results);
    layerA = *a;
    layerB = *b;
    layerD = *d;
    assert(app.getLayer<OrderedLayer<1>>(*a));
    assert(!app.getLayer<OrderedLayer<1>>(*b)); // wrong concrete type

    assert(app.order(SYN::Application::Phase::Lifecycle, *c, *a));
    assert(app.order(SYN::Application::Phase::Lifecycle, *a, *b));
    assert(app.order(SYN::Application::Phase::Lifecycle, *a, *d));
    assert(!app.order(SYN::Application::Phase::Lifecycle, *a, *b)); // duplicate
    assert(!app.order(SYN::Application::Phase::Lifecycle, *a, *a)); // self edge
    assert(
        !app.order(SYN::Application::Phase::Lifecycle, *a, {0, 0})); // invalid

    app.run();
    assert((execution == std::vector<int>{3, 1, 2, 4}));
    app.shutdown();
}
