#ifndef GRAPH_FLOW_CORE_WEIGHT_SEED_H
#define GRAPH_FLOW_CORE_WEIGHT_SEED_H

#include <DGtal/helpers/StdDefs.h>
#include <graph-flow/core/TerminalWeight.h>

namespace GraphFlow::Core::Weight {
/**
 * \brief Binds a set of points to a terminal: to the source (foreground) or to
 * the target (background).
 */
class Seed : public TerminalWeight {
 public:
  typedef DGtal::Z2i::DigitalSet DigitalSet;

  // points must outlive this object. They are not copied: copies of a DGtal set
  // share a reference counter that is not thread-safe.
  Seed(TerminalType terminalType, const DigitalSet& points, double penalty)
      : m_type(terminalType), m_points(points), m_penalty(penalty) {}

  double operator()(const Point& p) override {
    return m_points(p) ? m_penalty : 0;
  }

  double weight() const override { return 1.0; }
  TerminalType type() const override { return m_type; }
  NormalizationGroup normalizationGroup() const override {
    return NormalizationGroup::None;
  }

 private:
  TerminalType m_type;
  const DigitalSet& m_points;
  double m_penalty;
};
}  // namespace GraphFlow::Core::Weight

#endif  // GRAPH_FLOW_CORE_WEIGHT_SEED_H
