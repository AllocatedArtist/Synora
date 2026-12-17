#pragma once

namespace SYN {
// Represents a DAG. A directed edge from A to B means that A is a prerequisite
// to B.
class PhaseGraph {
  public:
    // Returns true if edge was added. Returns false if adding edge creates a
    // cycle
    bool addEdge(uint32_t from, uint32_t to);

    // Does nothing if node already exists.
    void addNode(uint32_t node);

    void removeNode(uint32_t node);

    // Returns true if a path exists from a to b
    bool pathExists(uint32_t a, uint32_t b) const;

    PhaseGraph reverse() const;

    // Order takes in the node index and outputs the node's registration order
    std::vector<uint32_t>
    topologicalSort(std::function<uint32_t(uint32_t)> order) const;

    // Check if there are any nodes in graph that connects to specified node
    bool hasDependents(uint32_t node) const;

    bool nodeExists(uint32_t node) const;

    // Returns true if there is a direct edge from a to b
    bool edgeExists(uint32_t a, uint32_t b) const;

  private:
    std::unordered_map<uint32_t, std::vector<uint32_t>> m_Graph;
};

class PhaseScheduler {
  public:
    PhaseScheduler() = default;
    ~PhaseScheduler() = default;

    PhaseGraph getGraph() const;

    // Automatically updates cache to topsorted graph
    void setGraph(const PhaseGraph &graph,
                  std::function<uint32_t(uint32_t)> order);

    std::vector<uint32_t> getSchedule() const;

  private:
    PhaseGraph m_Graph;
    std::vector<uint32_t> m_CachedSchedule;
};
} // namespace SYN
