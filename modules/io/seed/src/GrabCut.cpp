#include "graph-flow/io/seed/GrabCut.h"

#include <opencv2/imgproc.hpp>

namespace GraphFlow::IO::Seed {
GrabCutResult runGrabCut(const cv::Mat& image, const GrabCutSeeds& seeds,
                         int iterations) {
  GrabCutResult result;
  cv::Mat& mask = result.grabCutMask;

  mask = cv::Mat(image.size(), CV_8UC1, cv::Scalar(cv::GC_PR_BGD));
  if (!seeds.unknown.empty()) {
    cv::Mat sureBackground;
    cv::bitwise_not(seeds.unknown, sureBackground);
    mask.setTo(cv::GC_BGD, sureBackground);
  }
  if (!seeds.probablyForeground.empty())
    mask.setTo(cv::GC_PR_FGD, seeds.probablyForeground);
  mask.setTo(cv::GC_FGD, seeds.foreground);
  mask.setTo(cv::GC_BGD, seeds.background);

  cv::grabCut(image, mask, cv::Rect(), result.bgModel, result.fgModel,
              iterations, cv::GC_INIT_WITH_MASK);

  cv::compare(mask, cv::GC_PR_FGD, result.segMask, cv::CMP_EQ);
  result.segMask.setTo(255, seeds.foreground);
  return result;
}
}  // namespace GraphFlow::IO::Seed
