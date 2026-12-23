#ifndef GRAPH_FLOW_CORE_EVOLVE_H
#define GRAPH_FLOW_CORE_EVOLVE_H

#include <DGtal/helpers/StdDefs.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

#include "Iteration.h"
#include "parallel.h"

namespace GraphFlow::Core {
struct Candidate {
  std::unique_ptr<DGtal::Z2i::DigitalSet> ds;
  double value;
};

struct EvolutionParameters {
  int iterations;    // -1: iterate until the energy stops decreasing
  double tolerance;  // Stop if the energy changes less than it. -1: never
  int nThreads;
};

/**
 * \brief Moves a shape, at each iteration, to the best candidate found in its
 * neighborhood.
 *
 * @param ds Initial shape.
 * @param energyValue Energy of the initial shape.
 * @param neighborhood Shapes to visit around the current one.
 * @param optimize Computes the std::optional<Candidate> derived from a
 * neighbor shape. It is called from several threads.
 * @param icb Called with the initial, each intermediate and the final shape.
 * @return Final shape.
 */
template <class TNeighborhood, class TOptimize>
DGtal::Z2i::DigitalSet evolve(DGtal::Z2i::DigitalSet ds, double energyValue,
                              const TNeighborhood& neighborhood,
                              const TOptimize& optimize,
                              const EvolutionParameters& parameters,
                              const IterationCallback& icb) {
  typedef DGtal::Z2i::DigitalSet DigitalSet;

  int itNumber = 0;
  icb(Iteration(itNumber++, energyValue, ds, Iteration::Init));

  const size_t numNeighbors =
      std::distance(neighborhood.begin(), neighborhood.end());

  bool executing = true;
  while (executing) {
    std::vector<std::optional<Candidate>> candidates(numNeighbors);
    parallelFor(numNeighbors, parameters.nThreads, [&](size_t i) {
      DigitalSet neighbor(ds.domain());
      neighborhood.evaluateCandidate(neighbor, neighborhood.begin()[i], ds);
      if (!neighbor.empty()) candidates[i] = optimize(neighbor);
    });

    auto best = std::min_element(
        candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
          return a && (!b || a->value < b->value);
        });
    if (best == candidates.end() || !*best) break;

    const double change = (*best)->value - energyValue;
    bool updateSolution = true;
    if (parameters.iterations == -1) {
      // Without a limit of iterations, stop at the first one that does not
      // improve the solution
      executing = updateSolution = change < 0;
    } else {
      const bool converged =
          parameters.tolerance >= 0 && std::fabs(change) <= parameters.tolerance;
      executing = !converged && itNumber < parameters.iterations;
    }

    if (updateSolution) {
      ds = *(*best)->ds;
      energyValue = (*best)->value;
    }

    icb(Iteration(itNumber, energyValue, ds, Iteration::Running));
    ++itNumber;
  }

  icb(Iteration(itNumber, energyValue, ds, Iteration::End));
  return ds;
}
}  // namespace GraphFlow::Core

#endif  // GRAPH_FLOW_CORE_EVOLVE_H
