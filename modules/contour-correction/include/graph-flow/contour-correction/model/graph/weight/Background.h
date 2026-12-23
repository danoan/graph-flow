#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_BACKGROUND_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_BACKGROUND_H

#include <graph-flow/core/TerminalWeight.h>

#include "graph-flow/contour-correction/model/image/PixelCost.h"

namespace GraphFlow::ContourCorrection::Graph::Weight {
class Background : public GraphFlow::Core::TerminalWeight {
 public:
  typedef GraphFlow::Core::NormalizationGroup NormalizationGroup;

  Background(const Image::PixelCost &bkgCost, double regionalWeight)
      : bkgCost(bkgCost), regionalWeight(regionalWeight) {}

  double operator()(const Point &p) {
    return bkgCost(p);
  }

  double weight() const { return regionalWeight; }
  NormalizationGroup normalizationGroup() const {
    return NormalizationGroup::DataRelated;
  }

  TerminalType type() const { return TerminalType::Source; }

 private:
  const Image::PixelCost &bkgCost;
  double regionalWeight;
};
}  // namespace GraphFlow::ContourCorrection::Graph::Weight

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_BACKGROUND_H
