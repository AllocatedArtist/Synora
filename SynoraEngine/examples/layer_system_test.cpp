#include <SynoraEngine/core/ILayer.h>
#include <SynoraEngine/core/LayerRegistry.h>
#include <cassert>

struct TestLayer : SYN::ILayer {};

int main() {
    SYN::LayerRegistry registry;
    auto first = registry.addLayer<TestLayer>();
    auto second = registry.addLayer<TestLayer>();
    assert(first && second);
    assert(registry.isValidHandle(*first));
    assert(registry.getLayer(*first).has_value());
    assert(registry.getLayerOrder(*first).value() <
           registry.getLayerOrder(*second).value());
    assert(!registry.isValidHandle({0, 0})); // reserved internal slot
    assert(!registry.getLayer({99, 0}));

    auto removed = registry.removeLayer(*first);
    assert(removed.has_value());
    delete *removed;
    assert(!registry.isValidHandle(*first));
    assert(!registry.removeLayer(*first)); // stale handle
    auto reused = registry.addLayer<TestLayer>();
    assert(reused && reused->index == first->index);
    assert(reused->generation != first->generation);
    assert(!registry.getLatestHandle(99));
    assert(registry.getLatestHandle(reused->index) == reused);
}
