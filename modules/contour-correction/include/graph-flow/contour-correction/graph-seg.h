#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/core/evolve.h>

#include "model/GraphSegInput.h"
#include "model/GraphSegIteration.h"
#include "model/graph/GraphModel.h"

namespace GraphFlow::ContourCorrection {
typedef DGtal::Z2i::DigitalSet DigitalSet;

template <class TNeighborhood>
DigitalSet graphSeg(const GraphSegInput &gfi, TNeighborhood &&neighborhood,
                    std::ostream &os, IterationCallback &icb) {
  const double energyValue =
      Graph::evaluateData(gfi.dataWeightValidation, gfi.dataDistribution,
                          gfi.inputDS) +
      Graph::evaluateRegularization(gfi, gfi.inputDS);

  return GraphFlow::Core::evolve(
      gfi.inputDS, energyValue, neighborhood,
      [&gfi](const DigitalSet &segmentation) {
        return Graph::optimizeSegmentation(gfi, segmentation);
      },
      {gfi.iterations, gfi.tolerance, gfi.nThreads}, icb);
}
}  // namespace GraphFlow::ContourCorrection

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_H
