#pragma once

#include "ILayer.h"
#include "SynoraEngine/project/Project.h"
#include "WindowConfig.h"

#include "LayerRegistry.h"
#include "PhaseScheduler.h"

#define GLM_ENABLE_EXPERIMENTAL

namespace SYN {
class Window;
class Input;
class IRenderViewBackend;
class DebugDraw;

namespace gfx {
namespace gl {
class Context;
}
} // namespace gfx

struct EngineContext {
    std::unique_ptr<Window> window;
    std::unique_ptr<gfx::gl::Context> glContext;

    ProjectConfig projectConfig;

    std::unique_ptr<Input> inputManager;
    std::unique_ptr<DebugDraw> debugDraw;
    std::unique_ptr<IRenderViewBackend> renderer;

    LayerHandle sceneManager;
    LayerHandle renderViewBuilder;
    LayerHandle computeBoundsSystem;
    LayerHandle animationPlayerSystem;
    LayerHandle cameraSystem;

    WindowConfig windowConfig;
};

class Application final {
  public:
    enum class Phase { Lifecycle, Update, FixedUpdate, Render, UIRender };

  public:
    void init();
    void run();
    void shutdown();

    void setFixedDelta(float delta);
    float getFixedDelta() const;

    static Application &get() {
        if (s_Instance == nullptr) {
            s_Instance = new Application();
        }
        return *s_Instance;
    }

    ~Application() = default;

    std::unique_ptr<Input> &getInput();

    EngineContext &getEngineContext();
    const EngineContext &getEngineContext() const;

    template <std::derived_from<ILayer> T, typename... Args>
    std::optional<LayerHandle> addLayer(Args &&...args) {
        std::optional<LayerHandle> layerHandle = m_Layers.addLayer<T>(args...);
        if (!layerHandle.has_value())
            return std::nullopt;

        m_PendingLayerInsertions.insert(layerHandle.value());

        return layerHandle;
    }

    template <std::derived_from<ILayer> T>
    std::optional<T *> getLayer(LayerHandle handle) {
        if (!m_Layers.isValidHandle(handle))
            return std::nullopt;

        ILayer *layer = m_Layers.getLayer(handle).value();

        T *layerCast = dynamic_cast<T *>(layer);

        if (layerCast == nullptr)
            return std::nullopt;

        return layerCast;
    }

    void removeLayer(LayerHandle handle);

    bool order(Phase phase, LayerHandle a, LayerHandle b);

  private:
    Application();

  private:
    float m_FixedDelta;

  private:
    using LayerHandleSet = std::unordered_set<LayerHandle, LayerHandleHash>;
    LayerHandleSet m_PendingLayerRemovals;
    LayerHandleSet m_PendingLayerInsertions;

    using LayerEdges =
        std::unordered_map<LayerHandle, LayerHandleSet, LayerHandleHash>;
    std::unordered_map<Phase, LayerEdges> m_PendingLayerEdges;

    LayerRegistry m_Layers;
    std::unordered_map<Phase, PhaseScheduler> m_LayerScheduler;

    void flushLayers();

  private:
    static Application *s_Instance;

    EngineContext m_EngineContext;

    bool m_IsRunning{};
};
} // namespace SYN
