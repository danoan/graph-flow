#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_GRAPHMODEL_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_GRAPHMODEL_H

#include <graph-flow/core/evolve.h>

#include <optional>

#include "graph-flow/contour-correction/model/GraphSegInput.h"
#include "graph-flow/contour-correction/model/image/DataDistribution.h"

namespace GraphFlow::ContourCorrection::Graph {
typedef DGtal::Z2i::DigitalSet DigitalSet;

double evaluateData(double weight_coefficient, const Image::DataDistribution& data_distribution, const DigitalSet& ds);
double evaluateRegularization(const GraphSegInput& gfi, const DigitalSet& ds);
double evaluateRegularization(const GraphSegInput& gfi, const DigitalSet& ds,
                              const DigitalSet& belMask);

/**
 * \brief Corrects the contour of a segmentation, and evaluates the energy of
 * the result. There is no candidate if the segmentation vanishes.
 */
std::optional<GraphFlow::Core::Candidate> optimizeSegmentation(
    const GraphSegInput& gfi, const DigitalSet& segmentation);
}  // namespace GraphFlow::ContourCorrection::Graph

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_GRAPHMODEL_H
