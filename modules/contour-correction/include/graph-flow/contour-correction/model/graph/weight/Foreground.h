#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_FOREGROUND_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_FOREGROUND_H

#include <graph-flow/core/TerminalWeight.h>

#include "graph-flow/contour-correction/model/image/PixelCost.h"

namespace GraphFlow::ContourCorrection::Graph::Weight {
class Foreground : public GraphFlow::Core::TerminalWeight {
 public:
 typedef GraphFlow::Core::NormalizationGroup NormalizationGroup;

  Foreground(const Image::PixelCost &frgCost, double regionalWeight)
      : frgCost(frgCost), regionalWeight(regionalWeight) {}

  double operator()(const Point &p) {
    return frgCost(p);
  }

  double weight() const { return regionalWeight; }
  NormalizationGroup normalizationGroup() const { return NormalizationGroup::DataRelated; }

  TerminalType type() const { return TerminalType::Target; }

 private:
  const Image::PixelCost &frgCost;
  double regionalWeight;
};
}  // namespace GraphFlow::ContourCorrection::Graph::Weight

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_FOREGROUND_H
