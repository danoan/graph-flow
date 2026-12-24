#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_DATADISTRIBUTION_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_DATADISTRIBUTION_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/io/seed/GrabCutObject.h>

#include "graph-flow/contour-correction/model/image/PixelCost.h"

namespace GraphFlow::ContourCorrection::Image {
/**
 * \brief GrabCut segmentation of an image, and the foreground and background
 * color models that come with it.
 */
struct DataDistribution {
  typedef GraphFlow::IO::Seed::GrabCutObject GrabCutObject;
  typedef DGtal::Z2i::DigitalSet DigitalSet;

  DataDistribution(const GrabCutObject& _gco, int grabcutIterations);

  GrabCutObject gco;
  cv::Mat segResultImg;

  PixelCost fgCost;
  PixelCost bgCost;

  DigitalSet fgSeeds;
  DigitalSet bgSeeds;
};
}  // namespace GraphFlow::ContourCorrection::Image

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_DATADISTRIBUTION_H
