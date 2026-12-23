#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_PIXELCOST_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_PIXELCOST_H

#include <DGtal/helpers/StdDefs.h>

#include <cmath>
#include <opencv2/core.hpp>

#include "GMM.h"

namespace GraphFlow::ContourCorrection::Image {
/**
 * \brief Negative log-likelihood of each pixel of an image with respect to a
 * color distribution.
 */
class PixelCost {
 public:
  typedef DGtal::Z2i::Point Point;

  PixelCost() = default;
  PixelCost(const cv::Mat &img, const GMM &gmm) : cost(img.size()) {
    for (int r = 0; r < img.rows; ++r) {
      for (int c = 0; c < img.cols; ++c) {
        cost(r, c) = -std::log(gmm(img.at<cv::Vec3b>(r, c)) + 1.0e-20);
      }
    }
  }

  // The y-axis of digital sets points up, while image rows go down.
  double operator()(const Point &p) const {
    return cost(cost.rows - p[1] - 1, p[0]);
  }

 private:
  cv::Mat_<double> cost;
};
}  // namespace GraphFlow::ContourCorrection::Image

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_PIXELCOST_H
