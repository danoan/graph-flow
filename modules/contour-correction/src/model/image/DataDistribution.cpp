#include "graph-flow/contour-correction/model/image/DataDistribution.h"

#include <graph-flow/io/seed/GrabCut.h>
#include <graph-flow/utils/digital/representation.h>

#include "graph-flow/contour-correction/model/image/GMM.h"

namespace GraphFlow::ContourCorrection::Image {
namespace {
DGtal::Z2i::Domain imageDomain(const cv::Mat& img) {
  return DGtal::Z2i::Domain(DGtal::Z2i::Point(0, 0),
                            DGtal::Z2i::Point(img.cols - 1, img.rows - 1));
}
}  // namespace

DataDistribution::DataDistribution(const GrabCutObject& _gco,
                                   int grabcutIterations)
    : gco(_gco),
      fgSeeds(imageDomain(_gco.inputImage)),
      bgSeeds(imageDomain(_gco.inputImage)) {
  using namespace GraphFlow::IO::Seed;

  GrabCutSeeds seeds;
  getSeedMasks(gco, seeds.foreground, seeds.background, seeds.unknown);

  const GrabCutResult result =
      runGrabCut(gco.inputImage, seeds, grabcutIterations);
  gco.grabCutMask = result.grabCutMask;
  gco.segMask = result.segMask;
  gco.inputImage.copyTo(segResultImg, gco.segMask);

  fgCost = PixelCost(gco.inputImage, GMM(result.fgModel));
  bgCost = PixelCost(gco.inputImage, GMM(result.bgModel));

  using GraphFlow::Utils::Digital::Representation::CVMatToDigitalSet;
  CVMatToDigitalSet(fgSeeds, seeds.foreground);
  CVMatToDigitalSet(bgSeeds, seeds.background);
}
}  // namespace GraphFlow::ContourCorrection::Image
