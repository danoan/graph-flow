#ifndef GRAPH_FLOW_CORE_OPTIMIZATIONBAND_H
#define GRAPH_FLOW_CORE_OPTIMIZATIONBAND_H

#include <DGtal/helpers/StdDefs.h>

#include <memory>

#include "FlowGraph.h"

namespace GraphFlow::Core {
/**
 * \brief Points at a limited distance from the contour of a shape. The shape
 * must outlive the band.
 */
class OptimizationBand {
 public:
  typedef DGtal::Z2i::DigitalSet DigitalSet;

  OptimizationBand(const DigitalSet& shape, int width);

  /**
   * \brief Computes the shape that differs from the original only inside the
   * band, and whose contour is the minimum cut for the given weights.
   */
  std::unique_ptr<DigitalSet> optimize(
      const FlowGraph::TerminalWeightVector& twv,
      const FlowGraph::EdgeWeightVector& ewv) const;

  const DigitalSet& points() const { return m_points; }
  // Farthest points from the contour, in the interior and in the exterior.
  const DigitalSet& innerBorder() const { return m_innerBorder; }
  const DigitalSet& outerBorder() const { return m_outerBorder; }

 private:
  const DigitalSet& m_shape;
  DigitalSet m_points;
  DigitalSet m_innerBorder;
  DigitalSet m_outerBorder;
};
}  // namespace GraphFlow::Core

#endif  // GRAPH_FLOW_CORE_OPTIMIZATIONBAND_H
