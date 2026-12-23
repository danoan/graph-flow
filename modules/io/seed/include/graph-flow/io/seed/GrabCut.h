#ifndef GRAPHFLOW_IO_SEED_GRABCUT_H
#define GRAPHFLOW_IO_SEED_GRABCUT_H

#include <opencv2/core.hpp>

namespace GraphFlow::IO::Seed {
// Masks of the image regions with a known label.
struct GrabCutSeeds {
  cv::Mat foreground;
  cv::Mat background;
  cv::Mat unknown;             // If set, everything else is background.
  cv::Mat probablyForeground;  // Optional
};

struct GrabCutResult {
  cv::Mat grabCutMask;  // One of cv::GrabCutClasses for each pixel
  cv::Mat segMask;      // 255 at the segmented object
  cv::Mat bgModel;
  cv::Mat fgModel;
};

GrabCutResult runGrabCut(const cv::Mat& image, const GrabCutSeeds& seeds,
                         int iterations);
}  // namespace GraphFlow::IO::Seed

#endif  // GRAPHFLOW_IO_SEED_GRABCUT_H
