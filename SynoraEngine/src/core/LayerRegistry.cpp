#include <SynoraEngine/core/ILayer.h>
#include <SynoraEngine/core/LayerRegistry.h>

namespace SYN {
LayerRegistry::LayerRegistry() { addLayer<ILayer>(); }

std::optional<ILayer *> LayerRegistry::removeLayer(LayerHandle handle) {
    if (!isValidHandle(handle)) {
        spdlog::error("Failed to remove layer because handle is invalid");
        return std::nullopt;
    }

    auto &layer = m_Layers.at(handle.index);
    ++layer.generation;

    m_FreeSlots.push_back(handle.index);

    return layer.layer.release();
}

bool LayerRegistry::isValidHandle(LayerHandle handle) const {
    if (handle.index == 0)
        return false;

    if (handle.index >= m_Layers.size())
        return false;

    const auto &layer = m_Layers.at(handle.index);
    if (layer.generation != handle.generation)
        return false;

    for (uint32_t index : m_FreeSlots) {
        if (index == handle.index)
            return false;
    }

    return true;
}

std::optional<ILayer *> LayerRegistry::getLayer(LayerHandle handle) const {
    if (!isValidHandle(handle))
        return std::nullopt;
    return m_Layers.at(handle.index).layer.get();
}

std::optional<uint32_t> LayerRegistry::getLayerOrder(LayerHandle handle) const {
    if (!isValidHandle(handle))
        return std::nullopt;
    return m_Layers.at(handle.index).registrationOrder;
}

std::optional<LayerHandle>
LayerRegistry::getLatestHandle(uint32_t index) const {
    if (index >= m_Layers.size())
        return std::nullopt;
    for (uint32_t freeIndex : m_FreeSlots) {
        if (freeIndex == index)
            return std::nullopt;
    }

    LayerHandle handle;
    handle.index = index;
    handle.generation = m_Layers.at(index).generation;
    return handle;
}

} // namespace SYN
