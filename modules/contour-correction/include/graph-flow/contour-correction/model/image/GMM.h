#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_GMM_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_GMM_H

#include <opencv2/core.hpp>

namespace GraphFlow::ContourCorrection::Image {
/*
 GMM - Gaussian Mixture Model
 as implemented in grabcut.cpp file in opencv
*/
class GMM {
 public:
  static const int componentsCount = 5;

  /**
   * @param _model Model computed by cv::grabCut.
   */
  explicit GMM(const cv::Mat &_model);
  double operator()(const cv::Vec3d color) const;
  double operator()(int ci, const cv::Vec3d color) const;

 private:
  void calcInverseCovAndDeterm(int ci);

  cv::Mat model;
  const double *coefs;
  const double *mean;
  const double *cov;

  double inverseCovs[componentsCount][3][3];
  double covDeterms[componentsCount];
};
}  // namespace GraphFlow::ContourCorrection::Image

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_GMM_H
