#pragma once

#include <spdlog/spdlog.h>

namespace SYN {
class ILayer;

struct LayerHandle {
    uint32_t index = 0;
    uint32_t generation = 0;

    bool operator==(LayerHandle other) const {
        return index == other.index && generation == other.generation;
    }
};

struct LayerHandleHash {
    std::size_t operator()(const LayerHandle &handle) const {
        std::size_t a = std::hash<uint32_t>{}(handle.index);
        std::size_t b = std::hash<uint32_t>{}(handle.generation);

        return a ^ (b << 1);
    }
};

struct LayerSlot {
    std::unique_ptr<ILayer> layer;
    uint32_t registrationOrder = 0;
    uint32_t generation = 0;
};

class LayerRegistry {
  public:
    LayerRegistry();
    ~LayerRegistry() = default;

    template <std::derived_from<ILayer> T, typename... Args>
    std::optional<LayerHandle> addLayer(Args &&...args) {
        if (m_Layers.size() == std::numeric_limits<uint32_t>::max()) {
            spdlog::error("Unable to add new layer because max capacity has "
                          "been reached.");
            return std::nullopt;
        }

        LayerHandle handle;
        if (m_FreeSlots.empty()) {
            handle.index = m_Layers.size();
            handle.generation = 0;

            m_Layers.emplace_back(std::make_unique<T>(args...),
                                  m_RegistrationIndex++, 0);
        } else {
            handle.index = m_FreeSlots.back();
            m_FreeSlots.pop_back();

            auto &slot = m_Layers.at(handle.index);
            slot.layer = std::make_unique<T>(args...);
            slot.registrationOrder = m_RegistrationIndex++;

            handle.generation = slot.generation;
        }

        return handle;
    }

    std::optional<ILayer *> removeLayer(LayerHandle handle);

    bool isValidHandle(LayerHandle handle) const;

    std::optional<ILayer *> getLayer(LayerHandle handle) const;
    std::optional<uint32_t> getLayerOrder(LayerHandle handle) const;

    // Returns nullopt if no active handle is associated with index
    std::optional<LayerHandle> getLatestHandle(uint32_t index) const;

  private:
    uint32_t m_RegistrationIndex = 0;
    std::vector<LayerSlot> m_Layers;
    std::vector<uint32_t> m_FreeSlots;
};
} // namespace SYN
