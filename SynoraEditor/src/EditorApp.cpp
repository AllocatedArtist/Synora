#include "EditorApp.h"
#include "EditorPanel.h"

#include "SynoraEngine/core/Application.h"

using namespace SYE;

EditorApp::EditorApp() { m_ScenePanel = std::make_unique<EditorPanel>(); }
void EditorApp::onAttach() {
    auto &app = SYN::Application::get();
    auto &context = app.getEngineContext();

    m_ScenePanel->init(&context);
    // TODO: Push scene panel as layer!
    // m_Layers.push_front(m_ScenePanel.get());
}
EditorApp::~EditorApp() {}
