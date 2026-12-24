#include "graph-flow/shape-evolution/model/GraphModel.h"

#include <graph-flow/core/OptimizationBand.h>
#include <graph-flow/core/weight/Curvature.h>
#include <graph-flow/core/weight/Seed.h>
#include <graph-flow/utils/energy.h>

namespace GraphFlow::ShapeEvolution::Graph {
GraphFlow::Core::Candidate optimizeShape(const GraphFlowInput &gfi,
                                         const DigitalSet &shape) {
  using namespace GraphFlow::Core;

  const OptimizationBand band(shape, gfi.optBand);

  const double seedPenalty = M_PI * pow(gfi.radius, 2) * 1024;
  FlowGraph::TerminalWeightVector twv;
  twv.push_back(std::make_unique<Weight::Seed>(
      TerminalWeight::Source, band.innerBorder(), seedPenalty));
  twv.push_back(std::make_unique<Weight::Seed>(
      TerminalWeight::Target, band.outerBorder(), seedPenalty));

  FlowGraph::EdgeWeightVector ewv;
  ewv.push_back(
      std::make_unique<Weight::Curvature>(gfi.radius, gfi.h, shape, 1.0));

  auto solution = band.optimize(twv, ewv);
  const double energyValue =
      GraphFlow::Utils::Energy::elastica(*solution, gfi.vradius, gfi.h,
                                         gfi.alpha, gfi.beta, band.points());
  return {std::move(solution), energyValue};
}
}  // namespace GraphFlow::ShapeEvolution::Graph
