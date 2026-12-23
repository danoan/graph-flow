#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_HOMOGENEITY_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_HOMOGENEITY_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/core/EdgeWeight.h>

namespace GraphFlow::ContourCorrection::Graph::Weight {
class Homogeneity : public GraphFlow::Core::EdgeWeight {
 public:
  typedef GraphFlow::Core::NormalizationGroup NormalizationGroup;

  typedef DGtal::Z2i::DigitalSet DigitalSet;
  typedef EdgeWeight::Point Point;

  typedef std::map<Point, double> PointMap;

 public:
  Homogeneity(const cv::Mat &colorImage, double boundaryWeight)
      : img(colorImage), boundaryWeight(boundaryWeight) {}

  double operator()(const Point &p1, const Point &p2) {
    cv::Vec3d v1 = img.at<cv::Vec3b>(img.rows - p1[1] - 1, p1[0]);
    cv::Vec3d v2 = img.at<cv::Vec3b>(img.rows - p2[1] - 1, p2[0]);

    cv::Vec3d diff = v1 - v2;
    double s = fabs(diff[0]) + fabs(diff[1]) + fabs(diff[2]);

    Point pdiff = p1 - p2;
    double d = pow(pdiff[0], 2) + pow(pdiff[1], 2);
    double v = exp(-s * 1.0 / d);

    return v;
  }

  double weight() const { return boundaryWeight; }
  NormalizationGroup normalizationGroup() const {
    return NormalizationGroup::DataRelated;
  }

 private:
  const cv::Mat &img;
  double boundaryWeight;
};
}  // namespace GraphFlow::ContourCorrection::Graph::Weight

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_HOMOGENEITY_H
