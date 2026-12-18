#include <SynoraEngine/core/PhaseScheduler.h>
#include <cassert>
#include <unordered_map>

int main() {
    SYN::PhaseGraph graph;
    for (uint32_t n : {1u, 2u, 3u, 4u})
        graph.addNode(n);
    assert(graph.addEdge(1, 3));
    assert(graph.addEdge(2, 3));
    assert(graph.addEdge(3, 4));
    assert(!graph.addEdge(1, 3)); // duplicate
    assert(!graph.addEdge(9, 1)); // missing source
    assert(!graph.addEdge(1, 9)); // missing target
    assert(!graph.addEdge(4, 1)); // cycle
    assert(graph.pathExists(1, 4));
    assert(!graph.pathExists(4, 1));
    assert(graph.hasDependents(1));
    assert(!graph.hasDependents(4));

    const std::unordered_map<uint32_t, uint32_t> order{
        {1, 0}, {2, 1}, {3, 2}, {4, 3}};
    SYN::PhaseScheduler scheduler;
    scheduler.setGraph(graph, [&order](uint32_t n) { return order.at(n); });
    const auto schedule = scheduler.getSchedule();
    assert((schedule == std::vector<uint32_t>{1, 2, 3, 4}));
    assert(scheduler.getGraph().edgeExists(1, 3));

    graph.removeNode(3);
    assert(!graph.nodeExists(3));
    assert(!graph.edgeExists(1, 3));
    assert(!graph.edgeExists(2, 3));
    assert(!graph.edgeExists(3, 4));
    assert(!graph.pathExists(1, 4));

    // Removing a leaf leaves unrelated nodes and edges intact.
    graph.removeNode(4);
    assert(!graph.nodeExists(4));
    assert(graph.nodeExists(1));
    assert(graph.nodeExists(2));
    graph.removeNode(99); // removing a missing node is harmless
    assert(graph.nodeExists(1));
}
