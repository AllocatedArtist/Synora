#include <SynoraEngine/core/PhaseScheduler.h>

#include <spdlog/spdlog.h>

#include <queue>

namespace SYN {
bool PhaseGraph::addEdge(uint32_t from, uint32_t to) {
    if (!nodeExists(to)) {
        spdlog::error("Node {} needs to exist", to);
        return false;
    }

    if (!nodeExists(from)) {
        spdlog::error("Node {} needs to exist", from);
        return false;
    }

    if (edgeExists(from, to)) {
        spdlog::error("Edge from {} to {} already exists", from, to);
        return false;
    }

    if (pathExists(to, from)) {
        spdlog::error("Edge from {} to {} would create a circular dependency",
                      from, to);
        return false;
    }

    m_Graph.at(from).push_back(to);

    return true;
}

void PhaseGraph::addNode(uint32_t node) { m_Graph.try_emplace(node); }

void PhaseGraph::removeNode(uint32_t node) {
    auto it = m_Graph.find(node);
    if (it == m_Graph.cend())
        return;
    m_Graph.erase(it);

    for (auto &[current, neighbors] : m_Graph) {
        auto it = std::find(neighbors.cbegin(), neighbors.cend(), node);
        if (it != neighbors.end()) {
            neighbors.erase(it);
        }
    }
}

bool PhaseGraph::nodeExists(uint32_t node) const {
    return m_Graph.contains(node);
}

bool PhaseGraph::edgeExists(uint32_t a, uint32_t b) const {
    auto it = m_Graph.find(a);
    if (it == m_Graph.cend())
        return false;
    for (uint32_t node : it->second) {
        if (node == b)
            return true;
    }
    return false;
}

bool PhaseGraph::hasDependents(uint32_t node) const {
    auto it = m_Graph.find(node);
    if (it == m_Graph.cend())
        return false;
    return !it->second.empty();
}

bool PhaseGraph::pathExists(uint32_t a, uint32_t b) const {
    if (!nodeExists(a))
        return false;
    if (!nodeExists(b))
        return false;

    std::queue<uint32_t> queue;
    std::unordered_set<uint32_t> visited;

    visited.insert(a);
    queue.push(a);

    while (!queue.empty()) {
        uint32_t current = queue.front();

        if (current == b)
            return true;

        const auto &neighbors = m_Graph.at(current);
        for (uint32_t neighbor : neighbors) {
            if (visited.insert(neighbor).second) {
                queue.push(neighbor);
            }
        }

        queue.pop();
    }

    return false;
}

PhaseGraph PhaseGraph::reverse() const {
    PhaseGraph reverseGraph;

    for (const auto &[node, _] : m_Graph) {
        reverseGraph.addNode(node);
    }

    for (const auto &[node, neighbors] : m_Graph) {
        for (uint32_t neighbor : neighbors) {
            reverseGraph.addEdge(neighbor, node);
        }
    }

    return reverseGraph;
}

std::vector<uint32_t>
PhaseGraph::topologicalSort(std::function<uint32_t(uint32_t)> order) const {
    std::unordered_map<uint32_t, uint32_t> inDegree;

    for (const auto &[node, _] : m_Graph) {
        inDegree[node] = 0;
    }

    for (const auto &[_, neighbors] : m_Graph) {
        for (uint32_t neighbor : neighbors)
            ++inDegree[neighbor];
    }

    // (registration order, node index)
    using Entry = std::pair<uint32_t, uint32_t>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;

    for (const auto &[node, degreeIn] : inDegree) {
        if (degreeIn == 0)
            queue.push(std::make_pair(order(node), node));
    }

    std::vector<uint32_t> sortedOrder;

    while (!queue.empty()) {
        Entry top = queue.top();
        queue.pop();

        sortedOrder.push_back(top.second);

        for (uint32_t neighbor : m_Graph.at(top.second)) {
            --inDegree[neighbor];
            if (inDegree[neighbor] == 0) {
                queue.push(std::make_pair(order(neighbor), neighbor));
            }
        }
    }

    return sortedOrder;
}

std::vector<uint32_t> PhaseScheduler::getSchedule() const {
    return m_CachedSchedule;
}

PhaseGraph PhaseScheduler::getGraph() const { return m_Graph; }

void PhaseScheduler::setGraph(const PhaseGraph &graph,
                              std::function<uint32_t(uint32_t)> order) {
    m_Graph = graph;
    m_CachedSchedule = m_Graph.topologicalSort(order);
}

} // namespace SYN
