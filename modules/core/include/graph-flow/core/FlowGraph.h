#ifndef GRAPH_FLOW_CORE_FLOWGRAPH_H
#define GRAPH_FLOW_CORE_FLOWGRAPH_H

#include <DGtal/helpers/StdDefs.h>
#include <lemon/list_graph.h>
#include <lemon/preflow.h>

#include <memory>
#include <vector>

#include "EdgeWeight.h"
#include "TerminalWeight.h"

namespace GraphFlow::Core {
/**
 * \brief Minimum cut of the 4-connected graph of a set of points.
 *
 * Terminal and edge weights are scaled such that the largest value in each
 * normalization group is one.
 */
class FlowGraph {
 public:
  typedef DGtal::Z2i::DigitalSet DigitalSet;
  typedef DGtal::Z2i::Point Point;

  typedef lemon::ListDigraph ListDigraph;
  typedef ListDigraph::Node Node;
  typedef ListDigraph::ArcMap<double> ArcWeightMap;  // MinCut computation
  typedef lemon::Preflow<ListDigraph, ArcWeightMap> FlowComputer;

  typedef std::vector<std::unique_ptr<TerminalWeight>> TerminalWeightVector;
  typedef std::vector<std::unique_ptr<EdgeWeight>> EdgeWeightVector;

  FlowGraph(const DigitalSet& vertexSet, const TerminalWeightVector& twv,
            const EdgeWeightVector& ewv);

  ListDigraph digraph;
  ArcWeightMap arcWeightMap;

  Node terminalSource;
  Node terminalTarget;

  DigitalSet sourceNodes;
  double cutValue;

  std::vector<double> normalizationGroupFactors;

 private:
  void addArc(Node from, Node to, double capacity);
};
}  // namespace GraphFlow::Core

#endif  // GRAPH_FLOW_CORE_FLOWGRAPH_H
