#include <graph-flow/contour-correction/model/graph/GraphModel.h>
#include <graph-flow/io/seed/GrabCutObject.h>
#include <graph-flow/utils/digital/representation.h>

#include "catch.hpp"

using namespace GraphFlow::ContourCorrection;
using namespace GraphFlow::IO;
using namespace DGtal::Z2i;

// Colors that hardly vary have a likelihood density greater than one, hence a
// negative cost.
TEST_CASE("automatic data weight is positive if the data term is negative",
          "[contour-correction]") {
  const cv::Size size(60, 60);
  const cv::Rect object(20, 20, 20, 20);

  Seed::GrabCutObject gco;
  gco.inputImage = cv::Mat(size, CV_8UC3, cv::Scalar::all(255));
  gco.inputImage(object).setTo(cv::Scalar::all(0));
  gco.seeds = cv::Mat(size, CV_8UC3, cv::Scalar(Seed::PBFG_SEED_COLOR));
  gco.seeds.rowRange(0, 10).setTo(cv::Scalar(Seed::BG_SEED_COLOR));
  gco.seeds(cv::Rect(25, 25, 10, 10)).setTo(cv::Scalar(Seed::FG_SEED_COLOR));

  const Image::DataDistribution data(gco, 1);
  DigitalSet ds(Domain(Point(0, 0), Point(size.width - 1, size.height - 1)));
  GraphFlow::Utils::Digital::Representation::CVMatToDigitalSet(
      ds, data.gco.segMask);

  const double dataValue = Graph::evaluateData(1, data, ds);
  REQUIRE(dataValue < 0);

  const double weight = Graph::automaticDataWeight(data, ds, 10);
  CHECK(weight > 0);
  CHECK(weight * dataValue == Catch::Approx(-10));
}
