#ifndef GRAPH_FLOW_CORE_WEIGHT_CURVATURE_H
#define GRAPH_FLOW_CORE_WEIGHT_CURVATURE_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/core/EdgeWeight.h>
#include <graph-flow/utils/digital/set-operations.h>

#include <unordered_map>

namespace GraphFlow::Core::Weight {
/**
 * \brief Squared balance coefficient of a disk centered at the edge points,
 * which estimates their squared curvature.
 */
class Curvature : public EdgeWeight {
 public:
  typedef DGtal::Z2i::DigitalSet DigitalSet;
  typedef GraphFlow::Utils::Digital::SetOperations::DigitalBallIntersection
      DigitalBallIntersection;

  typedef std::unordered_map<Point, double> PointMap;

  Curvature(double radius, double gridStep, const DigitalSet &ds,
            double curvatureWeight,
            NormalizationGroup group = NormalizationGroup::None)
      : gridStep(gridStep),
        curvatureWeight(curvatureWeight),
        group(group),
        ballIntersection(radius, ds),
        halfBallArea(ballIntersection.digitalBall().size() / 2.0) {}

  double operator()(const Point &p1, const Point &p2) override {
    return (squaredCurvature(p1) + squaredCurvature(p2)) / 2.0;
  }

  double weight() const override { return curvatureWeight; }
  NormalizationGroup normalizationGroup() const override {
    return group;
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
  NormalizationGroup group;
  DigitalBallIntersection ballIntersection;
  double halfBallArea;
};
}  // namespace GraphFlow::Core::Weight

#endif  // GRAPH_FLOW_CORE_WEIGHT_CURVATURE_H
