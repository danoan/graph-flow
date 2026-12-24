#ifndef GRAPH_FLOW_CORE_ITERATION_H
#define GRAPH_FLOW_CORE_ITERATION_H

#include <DGtal/helpers/StdDefs.h>

#include <functional>

namespace GraphFlow::Core {
/**
 * \brief State of an evolution, as reported to its observers.
 */
struct Iteration {
  typedef DGtal::Z2i::DigitalSet DigitalSet;
  enum IterationState { Init, Running, End };

  Iteration(int iteration, double value, const DigitalSet& ds,
            IterationState iterationState)
      : iteration(iteration),
        value(value),
        ds(ds),
        iterationState(iterationState) {}

  int iteration;
  double value;
  const DigitalSet& ds;
  IterationState iterationState;
};

typedef std::function<void(const Iteration&)> IterationCallback;
}  // namespace GraphFlow::Core

#endif  // GRAPH_FLOW_CORE_ITERATION_H
