#include "graph-flow/core/OptimizationBand.h"

#include <graph-flow/utils/digital/misc.h>
#include <graph-flow/utils/digital/set-operations.h>

namespace GraphFlow::Core {
namespace {
// Smallest domain in which distances up to the band width are exact.
DGtal::Z2i::Domain bandDomain(const DGtal::Z2i::DigitalSet& shape, int width) {
  DGtal::Z2i::Point lb, ub;
  shape.computeBoundingBox(lb, ub);
  const DGtal::Z2i::Point margin(width + 1, width + 1);
  return DGtal::Z2i::Domain(lb - margin, ub + margin);
}
}  // namespace

OptimizationBand::OptimizationBand(const DigitalSet& shape, int width)
    : m_shape(shape),
      m_points(shape.domain()),
      m_innerBorder(shape.domain()),
      m_outerBorder(shape.domain()) {
  using namespace GraphFlow::Utils::Digital;

  const auto domain = bandDomain(shape, width);
  const auto interior = Misc::interiorDistanceTransform(domain, shape);
  const auto exterior = Misc::exteriorDistanceTransform(domain, shape);

  // The band of a shape close to the limits of its domain may exceed it.
  auto insert = [&shape](DigitalSet& to, const DigitalSet& from) {
    for (const auto& p : from) {
      if (shape.domain().isInside(p)) to.insert(p);
    }
  };
  insert(m_points, Misc::level(interior, width, 0));
  insert(m_points, Misc::level(exterior, width, 0));
  insert(m_innerBorder, Misc::level(interior, width, width - 1));
  insert(m_outerBorder, Misc::level(exterior, width, width - 1));
}

std::unique_ptr<OptimizationBand::DigitalSet> OptimizationBand::optimize(
    const FlowGraph::TerminalWeightVector& twv,
    const FlowGraph::EdgeWeightVector& ewv) const {
  const FlowGraph fg(m_points, twv, ewv);

  auto solution = std::make_unique<DigitalSet>(m_shape.domain());
  GraphFlow::Utils::Digital::SetOperations::setDifference(*solution, m_shape,
                                                          m_points);
  solution->insert(fg.sourceNodes.begin(), fg.sourceNodes.end());
  return solution;
}
}  // namespace GraphFlow::Core
