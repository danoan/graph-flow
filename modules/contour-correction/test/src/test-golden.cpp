#include <graph-flow/contour-correction/graph-seg.h>
#include <graph-flow/core/neighborhood/MorphologyNeighborhood.h>
#include <graph-flow/io/seed/GrabCutObject.h>
#include <graph-flow/utils/digital/representation.h>

#include <iomanip>
#include <sstream>
#include <vector>

#include "catch.hpp"

using namespace GraphFlow::ContourCorrection;
using namespace GraphFlow::Core::Neighborhood;

namespace {
struct Step {
  double energy;
  size_t size;
};

std::vector<Step> segmentCoala(int iterations, int nThreads) {
  using namespace DGtal::Z2i;
  const std::string gcoFilepath =
      std::string(MY_MAIN_DIR) +
      "/modules/contour-correction/test/input/coala.xml";
  // GrabCut initialises its colour models with OpenCV's global generator.
  cv::theRNG().state = 1;
  Image::DataDistribution DD(GraphFlow::IO::Seed::read(gcoFilepath), 1);

  cv::Mat grayscale;
  cv::cvtColor(DD.segResultImg, grayscale, cv::COLOR_RGB2GRAY, 1);
  DigitalSet ds(Domain(Point(0, 0), Point(grayscale.cols - 1, grayscale.rows - 1)));
  GraphFlow::Utils::Digital::Representation::CVMatToDigitalSet(ds, grayscale, 1);

  GraphSegInput gsi(ds, DD);
  gsi.iterations = iterations;
  gsi.nThreads = nThreads;
  gsi.dataWeightValidation = 0.001;

  std::vector<Step> steps;
  IterationCallback callback = [&steps](const GraphSegIteration& it) {
    steps.push_back({it.value, it.ds.size()});
  };

  std::ostringstream os;
  graphSeg(gsi, Morphology(Morphology::MorphologyElement::CIRCLE, 2), os,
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
TEST_CASE("contour correction reference run", "[contour-correction][golden]") {
  const std::vector<Step> fixedIterations = {
      {1548.67242542, 50270},
      {1505.99964759, 50171},
      {1501.44474821, 47488},
      {1498.49534095, 44938},
      {1498.49534095, 44938}};
  const std::vector<Step> untilNoImprovement = {
      {1548.67242542, 50270},
      {1505.99964759, 50171},
      {1501.44474821, 47488},
      {1498.49534095, 44938},
      {1497.73613003, 47525},
      {1497.58487926, 46445},
      {1496.89277676, 44040},
      {1496.60071248, 46558},
      {1496.60071248, 46558},
      {1496.60071248, 46558}};

  SECTION("fixed number of iterations") {
    requireSteps(segmentCoala(3, 1), fixedIterations);
  }

  SECTION("result does not depend on the number of threads") {
    requireSteps(segmentCoala(3, 4), fixedIterations);
  }

  SECTION("unlimited number of iterations") {
    requireSteps(segmentCoala(-1, 4), untilNoImprovement);
  }
}
