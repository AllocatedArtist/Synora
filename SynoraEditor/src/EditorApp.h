#pragma once
#include "SynoraEngine/core/ILayer.h"

namespace SYE {
class EditorPanel;

class EditorApp : public SYN::ILayer {
  public:
    EditorApp();

    void onAttach() override;
    ~EditorApp() override;

  private:
    std::unique_ptr<EditorPanel> m_ScenePanel{};
};
} // namespace SYE
