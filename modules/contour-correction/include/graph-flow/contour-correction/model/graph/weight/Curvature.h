#ifndef GRAPH_FLOW_IMAGE_SEGMENTATION_CURVATURE_H
#define GRAPH_FLOW_IMAGE_SEGMENTATION_CURVATURE_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/core/EdgeWeight.h>
#include <graph-flow/utils/digital/set-operations.h>

#include <unordered_map>

namespace GraphFlow::ContourCorrection::Graph::Weight {
class Curvature : public GraphFlow::Core::EdgeWeight {
 public:
  typedef GraphFlow::Core::NormalizationGroup NormalizationGroup;
  typedef DGtal::Z2i::DigitalSet DigitalSet;
  typedef GraphFlow::Utils::Digital::SetOperations::DigitalBallIntersection
      DigitalBallIntersection;
  typedef EdgeWeight::Point Point;

  typedef std::unordered_map<Point, double> PointMap;

 public:
  Curvature(double radius, double gridStep, const DigitalSet &ds,
            double curvatureWeight)
      : gridStep(gridStep),
        curvatureWeight(curvatureWeight),
        ballIntersection(radius, ds),
        halfBallArea(ballIntersection.digitalBall().size() / 2.0) {}

  double operator()(const Point &p1, const Point &p2) {
    return (squaredCurvature(p1) + squaredCurvature(p2)) / 2.0;
  }

  double weight() const { return curvatureWeight; }
  NormalizationGroup normalizationGroup() const {
    return NormalizationGroup::GeometryRelated;
  }

 private:
  // Balance coefficient of p. Memoized because p is shared by several edges.
  double squaredCurvature(const Point &p) {
    auto [it, isNew] = coefficients.try_emplace(p, 0);
    if (isNew) {
      it->second = pow(halfBallArea - (double)ballIntersection.size(p), 2) *
                   pow(gridStep, 2);
    }
    return it->second;
  }

  PointMap coefficients;
  double gridStep;
  double curvatureWeight;
  DigitalBallIntersection ballIntersection;
  double halfBallArea;
};
}  // namespace GraphFlow::ContourCorrection::Graph::Weight

#endif  // GRAPH_FLOW_IMAGE_SEGMENTATION_CURVATURE_H
