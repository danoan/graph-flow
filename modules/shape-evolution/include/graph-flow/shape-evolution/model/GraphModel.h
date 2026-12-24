#ifndef GRAPH_FLOW_SHAPE_EVOLUTION_GRAPHMODEL_H
#define GRAPH_FLOW_SHAPE_EVOLUTION_GRAPHMODEL_H

#include <graph-flow/core/evolve.h>

#include "graph-flow/shape-evolution/model/GraphFlowInput.h"

namespace GraphFlow::ShapeEvolution::Graph {
typedef DGtal::Z2i::DigitalSet DigitalSet;

/**
 * \brief Reduces the squared curvature of the contour of a shape, and evaluates
 * the elastica of the result.
 */
GraphFlow::Core::Candidate optimizeShape(const GraphFlowInput &gfi,
                                         const DigitalSet &shape);
}  // namespace GraphFlow::ShapeEvolution::Graph

#endif  // GRAPH_FLOW_SHAPE_EVOLUTION_GRAPHMODEL_H
