#include <graph-flow/core/evolve.h>
#include <graph-flow/core/neighborhood/MorphologyNeighborhood.h>
#include <graph-flow/utils/digital/shapes.h>

#include <atomic>
#include <stdexcept>
#include <vector>

#include "catch.hpp"

using namespace GraphFlow::Core;

TEST_CASE("parallelFor", "[core][parallel]") {
  // The number of threads may be larger than the number of calls or invalid.
  const int nThreads = GENERATE(0, 1, 4, 100);

  SECTION("calls the body once for each index") {
    std::vector<std::atomic<int>> calls(50);
    parallelFor(calls.size(), nThreads, [&](size_t i) { ++calls[i]; });
    for (const auto& c : calls) REQUIRE(c == 1);
  }

  SECTION("forwards exceptions") {
    REQUIRE_THROWS_AS(parallelFor(50, nThreads,
                                  [](size_t i) {
                                    if (i == 7) throw std::runtime_error("");
                                  }),
                      std::runtime_error);
  }
}

TEST_CASE("evolve", "[core][evolve]") {
  using GraphFlow::Core::Neighborhood::Morphology;
  typedef DGtal::Z2i::DigitalSet DigitalSet;

  const DigitalSet ball = GraphFlow::Utils::Digital::Shapes::ball(1, 0, 0, 10);
  const Morphology neighborhood(Morphology::MorphologyElement::CIRCLE, 1);
  auto areaEnergy = [](const DigitalSet& ds) {
    return Candidate{std::make_unique<DigitalSet>(ds), (double)ds.size()};
  };

  int calls = 0;
  IterationCallback icb = [&calls](const Iteration&) { ++calls; };

  SECTION("goes to the best neighbor") {
    DigitalSet out =
        evolve(ball, ball.size(), neighborhood, areaEnergy, {1, -1, 2}, icb);
    REQUIRE(out.size() < ball.size());
    REQUIRE(calls == 3);
  }

  SECTION("keeps the best shape without a limit of iterations") {
    auto inverseAreaEnergy = [](const DigitalSet& ds) {
      return Candidate{std::make_unique<DigitalSet>(ds), 1.0 / ds.size()};
    };
    DigitalSet out =
        evolve(ball, 0, neighborhood, inverseAreaEnergy, {-1, -1, 2}, icb);
    REQUIRE(out.size() == ball.size());
  }

  SECTION("stops if there are no candidates") {
    auto noCandidate = [](const DigitalSet&) {
      return std::optional<Candidate>();
    };
    DigitalSet out =
        evolve(ball, 0, neighborhood, noCandidate, {5, -1, 2}, icb);
    REQUIRE(out.size() == ball.size());
    REQUIRE(calls == 2);
  }
}
