#include <graph-flow/core/neighborhood/MorphologyNeighborhood.h>
#include <graph-flow/shape-evolution/shape-evolution.h>
#include <graph-flow/utils/digital/shapes.h>
#include <graph-flow/utils/digital/transform.h>

#include <iomanip>
#include <sstream>
#include <vector>

#include "catch.hpp"

using namespace GraphFlow::ShapeEvolution;
using namespace GraphFlow::Core::Neighborhood;

namespace {
struct Step {
  double energy;
  size_t size;
};

std::vector<Step> evolveFlower(int iterations, int nThreads) {
  namespace Digital = GraphFlow::Utils::Digital;
  DigitalSet ds = Digital::Transform::bottomLeftBoundingBoxAtOrigin(
      Digital::Shapes::flower(0.5, 0, 0, 20, 10, 2),
      DGtal::Z2i::Point(40, 40));

  GraphFlowInput gfi(ds);
  gfi.h = 0.5;
  gfi.iterations = iterations;
  gfi.nThreads = nThreads;

  std::vector<Step> steps;
  IterationCallback callback = [&steps](const GraphFlowIteration& it) {
    steps.push_back({it.value, it.ds.size()});
  };

  std::ostringstream os;
  graphFlow(gfi, Morphology(Morphology::MorphologyElement::CIRCLE, 2), os,
            callback);
  return steps;
}

void requireSteps(const std::vector<Step>& actual,
                  const std::vector<Step>& expected) {
  std::ostringstream trace;
  trace << std::setprecision(12);
  for (const Step& s : actual) trace << "{" << s.energy << ", " << s.size << "}, ";
  INFO("Actual steps: " << trace.str());

  REQUIRE(actual.size() == expected.size());
  for (size_t i = 0; i < expected.size(); ++i) {
    CAPTURE(i);
    CHECK(actual[i].size == expected[i].size);
    CHECK(actual[i].energy == Catch::Approx(expected[i].energy).epsilon(1e-6));
  }
}
}  // namespace

// Reference values: one {energy, number of pixels} pair per callback. Update
// them only together with an intended change of the algorithm.
TEST_CASE("shape evolution reference run", "[shape-evolution][golden]") {
  const std::vector<Step> fixedIterations = {
      {14.7727368923, 7481},
      {11.4711312043, 8489},
      {8.78397227656, 8886},
      {7.67395201113, 7957},
      {7.12893385827, 8316},
      {6.69893869768, 8661},
      {6.03364917249, 9016},
      {6.03364917249, 9016}};

  SECTION("fixed number of iterations") {
    requireSteps(evolveFlower(6, 1), fixedIterations);
  }

  SECTION("result does not depend on the number of threads") {
    requireSteps(evolveFlower(6, 4), fixedIterations);
  }

  SECTION("unlimited number of iterations") {
    const std::vector<Step> steps = evolveFlower(-1, 4);
    REQUIRE(steps.size() == 62);
    requireSteps({steps.end() - 3, steps.end()}, {{1.28329506643, 1276},
                                                  {1.28329506643, 1276},
                                                  {1.28329506643, 1276}});
  }
}
