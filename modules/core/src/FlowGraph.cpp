#include "graph-flow/core/FlowGraph.h"

#include <algorithm>
#include <unordered_map>

namespace GraphFlow::Core {
namespace {
typedef FlowGraph::Point Point;
typedef FlowGraph::Node Node;

struct Vertex {
  Point point;
  Node node;
};

struct Edge {
  const Vertex& first;
  const Vertex& second;
};

// Values of an edge weight in each direction of an edge.
struct EdgeValue {
  double forward;
  double backward;
};

std::vector<Edge> connectNeighbors(const std::vector<Vertex>& vertices) {
  std::unordered_map<Point, const Vertex*> vertexAt;
  vertexAt.reserve(vertices.size());
  for (const Vertex& v : vertices) vertexAt[v.point] = &v;

  // Looking at half of the neighborhood visits each edge exactly once.
  std::vector<Edge> edges;
  edges.reserve(2 * vertices.size());
  for (const Vertex& v : vertices) {
    for (const Point& step : {Point(1, 0), Point(0, 1)}) {
      auto neighbor = vertexAt.find(v.point + step);
      if (neighbor != vertexAt.end()) edges.push_back({v, *neighbor->second});
    }
  }
  return edges;
}

// Factors mapping the largest value of each normalization group to one.
class Normalization {
 public:
  void add(NormalizationGroup group, double value) {
    m_max[group] = std::max(m_max[group], value);
  }

  std::vector<double> factors() const {
    std::vector<double> f(NormalizationGroup::ENUM_LENGTH, 1.0);
    for (int group = 0; group < NormalizationGroup::ENUM_LENGTH; ++group) {
      if (group != NormalizationGroup::None && m_max[group] > 0)
        f[group] = 1.0 / m_max[group];
    }
    return f;
  }

 private:
  double m_max[NormalizationGroup::ENUM_LENGTH] = {};
};
}  // namespace

FlowGraph::FlowGraph(const DigitalSet& vertexSet,
                     const TerminalWeightVector& twv,
                     const EdgeWeightVector& ewv)
    : arcWeightMap(digraph),
      terminalSource(digraph.addNode()),
      terminalTarget(digraph.addNode()),
      sourceNodes(vertexSet.domain()) {
  std::vector<Vertex> vertices;
  vertices.reserve(vertexSet.size());
  for (const Point& p : vertexSet) vertices.push_back({p, digraph.addNode()});
  const std::vector<Edge> edges = connectNeighbors(vertices);

  // Weights are costly. Evaluate them once, and use the values both to
  // normalize and to set the capacities.
  Normalization normalization;

  std::vector<std::vector<double>> terminalValues(twv.size());
  for (size_t i = 0; i < twv.size(); ++i) {
    terminalValues[i].reserve(vertices.size());
    for (const Vertex& v : vertices) {
      const double value = (*twv[i])(v.point);
      terminalValues[i].push_back(value);
      normalization.add(twv[i]->normalizationGroup(), value);
    }
  }

  std::vector<std::vector<EdgeValue>> edgeValues(ewv.size());
  for (size_t i = 0; i < ewv.size(); ++i) {
    edgeValues[i].reserve(edges.size());
    for (const Edge& e : edges) {
      const EdgeValue value{(*ewv[i])(e.first.point, e.second.point),
                            (*ewv[i])(e.second.point, e.first.point)};
      edgeValues[i].push_back(value);
      normalization.add(ewv[i]->normalizationGroup(),
                        std::max(value.forward, value.backward));
    }
  }

  normalizationGroupFactors = normalization.factors();

  digraph.reserveArc(twv.size() * vertices.size() +
                     2 * ewv.size() * edges.size());
  for (size_t i = 0; i < twv.size(); ++i) {
    const double scale =
        normalizationGroupFactors[twv[i]->normalizationGroup()] *
        twv[i]->weight();
    const bool fromSource = twv[i]->type() == TerminalWeight::Source;
    for (size_t j = 0; j < vertices.size(); ++j) {
      const double capacity = scale * terminalValues[i][j];
      if (fromSource)
        addArc(terminalSource, vertices[j].node, capacity);
      else
        addArc(vertices[j].node, terminalTarget, capacity);
    }
  }

  for (size_t i = 0; i < ewv.size(); ++i) {
    const double scale =
        normalizationGroupFactors[ewv[i]->normalizationGroup()] *
        ewv[i]->weight();
    for (size_t j = 0; j < edges.size(); ++j) {
      const Edge& e = edges[j];
      addArc(e.first.node, e.second.node, scale * edgeValues[i][j].forward);
      addArc(e.second.node, e.first.node, scale * edgeValues[i][j].backward);
    }
  }

  FlowComputer flow(digraph, arcWeightMap, terminalSource, terminalTarget);
  flow.run();

  cutValue = flow.flowValue();
  for (const Vertex& v : vertices) {
    if (flow.minCut(v.node)) sourceNodes.insert(v.point);
  }
}

void FlowGraph::addArc(Node from, Node to, double capacity) {
  arcWeightMap[digraph.addArc(from, to)] = capacity;
}

}  // namespace GraphFlow::Core
