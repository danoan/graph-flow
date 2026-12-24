#ifndef GRAPH_FLOW_SHAPE_EVOLUTION_SHAPE_EVOLUTION_H
#define GRAPH_FLOW_SHAPE_EVOLUTION_SHAPE_EVOLUTION_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/core/evolve.h>
#include <graph-flow/utils/energy.h>

#include "model/GraphFlowInput.h"
#include "model/GraphFlowIteration.h"
#include "model/GraphModel.h"

namespace GraphFlow::ShapeEvolution {
typedef DGtal::Z2i::DigitalSet DigitalSet;

template <class TNeighborhood>
void graphFlow(const GraphFlowInput &gfi, TNeighborhood &&neighborhood,
               std::ostream &os, IterationCallback &icb) {
  const double energyValue = GraphFlow::Utils::Energy::elastica(
      gfi.inputDS, gfi.vradius, gfi.h, gfi.alpha, gfi.beta);

  GraphFlow::Core::evolve(
      gfi.inputDS, energyValue, neighborhood,
      [&gfi](const DigitalSet &shape) {
        return Graph::optimizeShape(gfi, shape);
      },
      {gfi.iterations, gfi.tolerance, gfi.nThreads}, icb);
}
}  // namespace GraphFlow::ShapeEvolution

#endif  // GRAPH_FLOW_SHAPE_EVOLUTION_SHAPE_EVOLUTION_H
