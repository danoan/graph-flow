#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_DATAFIDELITY_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_DATAFIDELITY_H

#include <graph-flow/core/TerminalWeight.h>

#include "graph-flow/contour-correction/model/image/PixelCost.h"

namespace GraphFlow::ContourCorrection::Graph::Weight {
/**
 * \brief Cost of separating a pixel from a terminal. The cost of labeling a
 * pixel as foreground goes to the target, and vice versa.
 */
class DataFidelity : public GraphFlow::Core::TerminalWeight {
 public:
  typedef GraphFlow::Core::NormalizationGroup NormalizationGroup;

  // cost must outlive this object.
  DataFidelity(TerminalType terminalType, const Image::PixelCost &cost,
               double dataWeight)
      : terminalType(terminalType), cost(cost), dataWeight(dataWeight) {}

  double operator()(const Point &p) override { return cost(p); }

  double weight() const override { return dataWeight; }
  TerminalType type() const override { return terminalType; }
  NormalizationGroup normalizationGroup() const override {
    return NormalizationGroup::DataRelated;
  }

 private:
  TerminalType terminalType;
  const Image::PixelCost &cost;
  double dataWeight;
};
}  // namespace GraphFlow::ContourCorrection::Graph::Weight

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_DATAFIDELITY_H
