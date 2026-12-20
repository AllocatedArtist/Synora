#include <GLFW/glfw3.h>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_vulkan.h>

#include <ImGuizmo.h>

#include <spdlog/spdlog.h>

#include <SynoraEngine/core/Application.h>
#include <SynoraEngine/core/Input.h>
#include <SynoraEngine/core/InputContext.h>
#include <SynoraEngine/core/Window.h>
#include <SynoraEngine/gfx/gl/GL.h>
#include <SynoraEngine/project/AssetManager.h>
#include <SynoraEngine/project/Project.h>
#include <SynoraEngine/renderer/DebugDraw.h>
#include <SynoraEngine/renderer/backends/IRenderViewBackend.h>
#include <SynoraEngine/scene/SceneManager.h>

#include "scene/systems/AnimationPlayerSystem.h"
#include "scene/systems/CameraSystem.h"
#include "scene/systems/ComputeBoundsSystem.h"
#include "scene/systems/RenderViewBuilder.h"

#include <tracy/Tracy.hpp>

#include <ranges>

using namespace SYN;

Application *Application::s_Instance = nullptr;
Application::Application() {
    m_EngineContext.window = std::make_unique<Window>();
    m_EngineContext.inputManager = std::make_unique<Input>();
    m_EngineContext.debugDraw = std::make_unique<DebugDraw>();

    ProjectConfig projectConfig{
        .resourceRoot = "", // todo add root
        .assetManager = std::make_unique<AssetManager>(),
    };
    m_EngineContext.projectConfig = std::move(projectConfig);
    m_EngineContext.windowConfig = WindowConfig{"Synora Engine", 1280, 720};

    m_FixedDelta = 1.0f / 60.0f;

    m_LayerScheduler.try_emplace(Phase::Lifecycle);
    m_LayerScheduler.try_emplace(Phase::Update);
    m_LayerScheduler.try_emplace(Phase::FixedUpdate);
    m_LayerScheduler.try_emplace(Phase::Render);
    m_LayerScheduler.try_emplace(Phase::UIRender);
}

void Application::init() {
    spdlog::set_level(spdlog::level::debug);
    // create window etc
    m_IsRunning = true;

    m_EngineContext.window->init(m_EngineContext.windowConfig);
    m_EngineContext.projectConfig.assetManager->init();
    m_EngineContext.inputManager->init(&m_EngineContext);

    if (m_EngineContext.windowConfig.openGLConfig.has_value()) {
        m_EngineContext.glContext = std::make_unique<gfx::gl::Context>(
            gfx::gl::Context::createContext(
                {m_EngineContext.window->getHandle(),
                 m_EngineContext.windowConfig.width,
                 m_EngineContext.windowConfig.height})
                .value());
        m_EngineContext.renderer =
            std::make_unique<gfx::gl::Renderer>(gfx::gl::RendererConfig{});
        m_EngineContext.renderer->init(&m_EngineContext);
    } else {
        // For other backends non-OpenGL this is where you can
        // set the renderer to something else.
    }

    m_EngineContext.sceneManager = addLayer<SceneManager>().value();

    m_EngineContext.cameraSystem = addLayer<CameraSystem>().value();

    m_EngineContext.animationPlayerSystem =
        addLayer<AnimationPlayerSystem>().value();

    m_EngineContext.computeBoundsSystem =
        addLayer<ComputeBoundsSystem>().value();

    m_EngineContext.renderViewBuilder = addLayer<RenderViewBuilder>().value();

    assert(m_Layers.isValidHandle(m_EngineContext.sceneManager) &&
           "Scene manager invalid");
    assert(m_Layers.isValidHandle(m_EngineContext.cameraSystem) &&
           "Camera system invalid");
    assert(m_Layers.isValidHandle(m_EngineContext.animationPlayerSystem) &&
           "Animation player system invalid");
    assert(m_Layers.isValidHandle(m_EngineContext.computeBoundsSystem) &&
           "Compute bounds system invalid");
    assert(m_Layers.isValidHandle(m_EngineContext.renderViewBuilder) &&
           "Render view builder invalid");

    order(Phase::Lifecycle, m_EngineContext.sceneManager,
          m_EngineContext.cameraSystem);

    order(Phase::Lifecycle, m_EngineContext.sceneManager,
          m_EngineContext.animationPlayerSystem);

    order(Phase::Lifecycle, m_EngineContext.sceneManager,
          m_EngineContext.computeBoundsSystem);

    order(Phase::Lifecycle, m_EngineContext.sceneManager,
          m_EngineContext.renderViewBuilder);
}

void Application::run() {
    bool usingGL = m_EngineContext.windowConfig.openGLConfig.has_value();

    // while running and window open
    double lastTime = glfwGetTime();
    while (m_IsRunning && m_EngineContext.window->isRunning()) {
        flushLayers();

        glfwPollEvents();

        if (usingGL) {
            ImGui_ImplOpenGL3_NewFrame();
        } else {
            ImGui_ImplVulkan_NewFrame();
        }

        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();

        m_EngineContext.inputManager->processInputQueue();

        {
            SceneManager *sceneManager =
                getLayer<SceneManager>(m_EngineContext.sceneManager).value();
            sceneManager->handleSwitch();
        }

        m_EngineContext.renderer->beforeDraw();

        double currentTime{glfwGetTime()};
        float dt{static_cast<float>(currentTime - lastTime)};
        lastTime = currentTime;

        for (uint32_t layerIndex :
             m_LayerScheduler.at(Phase::Update).getSchedule()) {
            LayerHandle layerHandle =
                m_Layers.getLatestHandle(layerIndex).value();
            ILayer *layer = m_Layers.getLayer(layerHandle).value();
            layer->onUpdate(dt);
        }

        while (dt > 0) {
            float delta = fminf(dt, m_FixedDelta);
            for (uint32_t layerIndex :
                 m_LayerScheduler.at(Phase::FixedUpdate).getSchedule()) {
                LayerHandle layerHandle =
                    m_Layers.getLatestHandle(layerIndex).value();
                ILayer *layer = m_Layers.getLayer(layerHandle).value();
                layer->onFixedUpdate(dt);
            }
            dt -= delta;
        }

        if (!usingGL) {
            for (uint32_t layerIndex :
                 m_LayerScheduler.at(Phase::UIRender).getSchedule()) {
                LayerHandle layerHandle =
                    m_Layers.getLatestHandle(layerIndex).value();
                ILayer *layer = m_Layers.getLayer(layerHandle).value();
                layer->onUIRender();
            }
            ImGui::Render();
            ImGui::EndFrame();

            for (uint32_t layerIndex :
                 m_LayerScheduler.at(Phase::Render).getSchedule()) {
                LayerHandle layerHandle =
                    m_Layers.getLatestHandle(layerIndex).value();
                ILayer *layer = m_Layers.getLayer(layerHandle).value();
                layer->onRender();
            }
        } else {
            for (uint32_t layerIndex :
                 m_LayerScheduler.at(Phase::Render).getSchedule()) {
                LayerHandle layerHandle =
                    m_Layers.getLatestHandle(layerIndex).value();
                ILayer *layer = m_Layers.getLayer(layerHandle).value();
                layer->onRender();
            }

            for (uint32_t layerIndex :
                 m_LayerScheduler.at(Phase::UIRender).getSchedule()) {
                LayerHandle layerHandle =
                    m_Layers.getLatestHandle(layerIndex).value();
                ILayer *layer = m_Layers.getLayer(layerHandle).value();
                layer->onUIRender();
            }

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            gfx::gl::Context *context = m_EngineContext.glContext.get();
            context->present();
        }

        m_EngineContext.projectConfig.assetManager->resolvePendingDeletions();
        m_EngineContext.renderer->afterDraw();

        if (usingGL) {
            m_EngineContext.glContext->flushDeferredDeletes();
        }

        FrameMark;
    }
}

void Application::setFixedDelta(float delta) {
    assert(delta > 0 && "Invalid delta passed!");
    m_FixedDelta = delta;
}

float Application::getFixedDelta() const { return m_FixedDelta; }

void Application::shutdown() {
    if (!m_EngineContext.windowConfig.openGLConfig.has_value()) {
        m_EngineContext.renderer->shutdown();
    }
}

std::unique_ptr<Input> &Application::getInput() {
    return m_EngineContext.inputManager;
}

EngineContext &Application::getEngineContext() { return m_EngineContext; }

const EngineContext &Application::getEngineContext() const {
    return m_EngineContext;
}

void Application::removeLayer(LayerHandle handle) {
    if (!m_Layers.isValidHandle(handle))
        return;
    m_PendingLayerRemovals.insert(handle);
}

bool Application::order(Phase phase, LayerHandle a, LayerHandle b) {
    bool invalidHandle = false;

    if (!m_Layers.isValidHandle(a)) {
        invalidHandle = true;
        spdlog::error("Cannot order layers with invalid handles ({}, {})",
                      a.index, a.generation);
    }

    if (!m_Layers.isValidHandle(b)) {
        invalidHandle = true;
        spdlog::error("Cannot order layers with invalid handles ({}, {})",
                      b.index, b.generation);
    }

    if (invalidHandle)
        return false;

    if (a == b) {
        spdlog::error("Cannot assign edge to self");
        return false;
    }

    return m_PendingLayerEdges[phase][a].insert(b).second;
}

void Application::flushLayers() {
    if (m_PendingLayerRemovals.empty() && m_PendingLayerInsertions.empty() &&
        m_PendingLayerEdges.empty())
        return;

    auto orderFunc = [this](uint32_t nodeIndex) {
        // Node index should always be an active handle
        LayerHandle handle = m_Layers.getLatestHandle(nodeIndex).value();
        return m_Layers.getLayerOrder(handle).value();
    };

    std::unordered_map<Phase, PhaseGraph> newGraphs;

    for (auto &[phase, scheduler] : m_LayerScheduler) {
        newGraphs.try_emplace(phase, scheduler.getGraph());
    }

    // Remove old nodes

    auto toRemove = [](const std::vector<uint32_t> &nodesToRemove,
                       uint32_t index) {
        for (uint32_t node : nodesToRemove) {
            if (index == node)
                return true;
        }
        return false;
    };

    auto commitNewGraphs = [this, &newGraphs, &orderFunc]() {
        for (auto &[phase, graph] : newGraphs) {
            m_LayerScheduler[phase].setGraph(graph, orderFunc);
        }
    };

    while (!m_PendingLayerRemovals.empty()) {
        const auto &lifecycleSchedule = m_LayerScheduler.at(Phase::Lifecycle);
        auto lifecycleGraph = lifecycleSchedule.getGraph();

        std::vector<uint32_t> nodesToRemove;

        for (LayerHandle handle : m_PendingLayerRemovals) {
            if (!lifecycleGraph.hasDependents(handle.index)) {
                nodesToRemove.push_back(handle.index);
                continue;
            }

            auto graphCopy = lifecycleGraph;
            for (LayerHandle other : m_PendingLayerRemovals) {
                if (handle == other)
                    continue;
                graphCopy.removeNode(other.index);
            }

            if (graphCopy.hasDependents(handle.index)) {
                spdlog::error("Cannot remove layer {} {} because active layers "
                              "still depend on it",
                              handle.index, handle.generation);
                continue;
            }

            nodesToRemove.push_back(handle.index);
        }

        m_PendingLayerRemovals.clear();

        auto toFree =
            lifecycleGraph.reverse().topologicalSort(orderFunc) |
            std::views::filter([&toRemove, &nodesToRemove](uint32_t index) {
                return toRemove(nodesToRemove, index);
            });

        for (uint32_t node : toFree) {
            LayerHandle handle = m_Layers.getLatestHandle(node).value();
            ILayer *layer = m_Layers.removeLayer(handle).value();

            for (auto &[_, graph] : newGraphs) {
                graph.removeNode(node);
            }

            layer->onDettach();

            delete layer;
        }

        commitNewGraphs();
    }

    // Insert new nodes

    while (!m_PendingLayerInsertions.empty()) {
        for (LayerHandle handle : m_PendingLayerInsertions) {
            if (!m_Layers.isValidHandle(handle))
                continue;

            for (auto &[_, graph] : newGraphs) {
                graph.addNode(handle.index);
            }
        }

        auto pendingInsertions = m_PendingLayerInsertions;
        m_PendingLayerInsertions.clear();

        // Add edges
        for (auto &[phase, edges] : m_PendingLayerEdges) {
            auto &graph = newGraphs.at(phase);
            for (auto &[current, neighbors] : edges) {
                for (auto neighbor : neighbors) {
                    bool added = graph.addEdge(current.index, neighbor.index);
                    if (!added) {
                        spdlog::error(
                            "Unable to add edge from layer ({},{}) to ({},{})",
                            current.index, current.generation, neighbor.index,
                            neighbor.generation);
                    }
                }
            }
        }
        m_PendingLayerEdges.clear();

        auto toAdd =
            newGraphs.at(Phase::Lifecycle).topologicalSort(orderFunc) |
            std::views::filter([this, &pendingInsertions](uint32_t node) {
                LayerHandle handle = m_Layers.getLatestHandle(node).value();
                return pendingInsertions.contains(handle);
            });

        for (uint32_t node : toAdd) {
            LayerHandle handle = m_Layers.getLatestHandle(node).value();

            ILayer *layer = m_Layers.getLayer(handle).value();

            layer->onAttach();
        }

        commitNewGraphs();
    }
}
