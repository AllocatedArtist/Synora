#pragma once

namespace SYN {
class ILayer {
  public:
    virtual ~ILayer() = default;
    virtual void onAttach() {};
    virtual void onDettach() {};

    virtual void onUpdate(float dt) {};

    virtual void onRender() {};
    virtual void onUIRender() {};

    // Delta is the fixed timestep
    virtual void onFixedUpdate(float dt) {};
};
} // namespace SYN
