#include <pybind11/functional.h>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>

#include <graph-flow/contour-correction/graph-seg.h>
#include <graph-flow/core/neighborhood/MorphologyNeighborhood.h>
#include <graph-flow/core/neighborhood/RandomNeighborhood.h>
#include <graph-flow/io/seed/GrabCutObject.h>
#include <graph-flow/shape-evolution/shape-evolution.h>
#include <graph-flow/utils/digital/morphology.h>
#include <graph-flow/utils/digital/representation.h>
#include <graph-flow/utils/digital/shapes.h>
#include <graph-flow/utils/digital/transform.h>
#include <graph-flow/utils/energy.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <opencv2/imgproc.hpp>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

namespace py = pybind11;
using namespace GraphFlow;
using DGtal::Z2i::DigitalSet;
using DGtal::Z2i::Domain;
using DGtal::Z2i::Point;

namespace {
typedef py::array_t<unsigned char, py::array::c_style | py::array::forcecast>
    ByteArray;

const std::set<std::string> SHAPES = {"triangle", "square", "pentagon",
                                      "heptagon", "ball",   "flower",
                                      "ellipse",  "bean"};

cv::Mat toColorImage(const ByteArray& array, const char* name) {
  if (array.ndim() != 3 || array.shape(2) != 3 || array.size() == 0)
    throw std::invalid_argument(std::string(name) +
                                " must be a (height, width, 3) array.");
  cv::Mat image(static_cast<int>(array.shape(0)),
                static_cast<int>(array.shape(1)), CV_8UC3);
  std::memcpy(image.data, array.data(), array.size());
  return image;
}

ByteArray toArray(const cv::Mat& image) {
  const cv::Mat m = image.isContinuous() ? image : image.clone();
  std::vector<py::ssize_t> shape = {m.rows, m.cols};
  if (m.channels() > 1) shape.push_back(m.channels());
  return ByteArray(shape, m.data);
}

// 255 at the points of the set. The y axis of a DigitalSet points upwards.
ByteArray toMask(const DigitalSet& ds) {
  const Point lb = ds.domain().lowerBound();
  const Point ub = ds.domain().upperBound();
  cv::Mat mask = cv::Mat::zeros(ub[1] - lb[1] + 1, ub[0] - lb[0] + 1, CV_8UC1);
  for (const Point& p : ds) {
    if (ds.domain().isInside(p))
      mask.at<unsigned char>(ub[1] - p[1], p[0] - lb[0]) = 255;
  }
  return toArray(mask);
}

// Reports the initial and the intermediate shapes. The state End is skipped
// because it repeats the last shape. An exception raised by the Python function
// interrupts the evolution.
Core::IterationCallback observer(const py::function& onIteration) {
  return [&onIteration](const Core::Iteration& it) {
    if (it.iterationState == Core::Iteration::End) return;
    py::gil_scoped_acquire acquire;
    onIteration(it.iteration, it.value, toMask(it.ds));
  };
}

template <class TRun>
void withNeighborhood(const std::string& type, int size, const TRun& run) {
  using Core::Neighborhood::Morphology;
  using Core::Neighborhood::Random;
  if (type == "morphology")
    run(Morphology(Morphology::MorphologyElement::CIRCLE, size));
  else if (type == "random")
    run(Random(size));
  else
    throw std::invalid_argument("Invalid neighborhood type: " + type);
}

void shapeEvolution(const std::string& shape, const py::function& onIteration,
                    double h, int border, int iterations, double radius,
                    double vradius, double alpha, double beta, int optBand,
                    double tolerance, int nThreads, int neighborhoodSize,
                    const std::string& neighborhoodType) {
  // resolveShape reads any other name as the path of an image
  if (!SHAPES.count(shape))
    throw std::invalid_argument("Unknown shape: " + shape);

  Core::IterationCallback callback = observer(onIteration);
  py::gil_scoped_release release;

  // Same preparation as in app/gf-shape-evolution
  DigitalSet ds = Utils::Digital::Transform::bottomLeftBoundingBoxAtOrigin(
      Utils::Digital::Shapes::resolveShape(shape, h),
      Point(border / h, border / h));

  ShapeEvolution::GraphFlowInput input(ds);
  input.h = h;
  input.border = border;
  input.iterations = iterations;
  input.radius = radius;
  input.vradius = vradius;
  input.alpha = alpha;
  input.beta = beta;
  input.optBand = optBand;
  input.tolerance = tolerance;
  input.nThreads = nThreads;
  input.neighborhoodSize = neighborhoodSize;

  std::ostringstream os;
  withNeighborhood(neighborhoodType, neighborhoodSize, [&](const auto& n) {
    ShapeEvolution::graphFlow(input, n, os, callback);
  });
}

py::dict segmentation(const ByteArray& image, const ByteArray& seeds,
                      const py::function& onIteration, int iterations,
                      double radius, double vradius, double alpha, int optBand,
                      double tolerance, int grabcutIterations,
                      double dataWeightCandidate, double dataWeightValidation,
                      double curvatureWeightCandidate,
                      double curvatureWeightValidation,
                      const std::string& validationWeightMode, int nThreads,
                      int neighborhoodSize,
                      const std::string& neighborhoodType, uint64_t rngState) {
  const bool automaticLength =
      validationWeightMode == "automatic-correction-length-data" ||
      validationWeightMode == "automatic-correction-length";
  const bool automaticData =
      validationWeightMode == "automatic-correction-length-data" ||
      validationWeightMode == "automatic-correction-data";
  if (!automaticLength && !automaticData && validationWeightMode != "manual")
    throw std::invalid_argument("Invalid validation weight mode: " +
                                validationWeightMode);

  IO::Seed::GrabCutObject gco;
  gco.inputImage = toColorImage(image, "image");
  gco.seeds = toColorImage(seeds, "seeds");
  if (gco.inputImage.size() != gco.seeds.size())
    throw std::invalid_argument("image and seeds must have the same size.");

  Core::IterationCallback callback = observer(onIteration);
  {
    py::gil_scoped_release release;

    // GrabCut initialises its colour models with OpenCV's global generator.
    // Setting its state makes a run repeatable.
    cv::theRNG().state = rngState;
    const ContourCorrection::Image::DataDistribution data(gco,
                                                          grabcutIterations);

    // Same preparation as in app/gf-segmentation
    cv::Mat grayscale;
    cv::cvtColor(data.segResultImg, grayscale, cv::COLOR_RGB2GRAY, 1);
    DigitalSet ds(
        Domain(Point(0, 0), Point(grayscale.cols - 1, grayscale.rows - 1)));
    Utils::Digital::Representation::CVMatToDigitalSet(ds, grayscale, 1);
    if (ds.empty())
      throw std::runtime_error(
          "GrabCut found no foreground. Try other seeds or another region.");

    ContourCorrection::GraphSegInput input(ds, data);

    if (automaticLength || automaticData) {
      DigitalSet belMask(ds.domain());
      Utils::Digital::Morphology::dilate(belMask, ds, 1);
      if (automaticLength) {
        const double perimeter = Utils::Energy::perimeter(ds, belMask, 1);
        alpha *= 4 * M_PI * M_PI / std::pow(perimeter, 2);
      }
      if (automaticData) {
        const double elastica =
            Utils::Energy::elastica(ds, radius, 1, 1, 1, belMask);
        dataWeightValidation *=
            ContourCorrection::Graph::automaticDataWeight(data, ds, elastica);
      }
    }

    input.alpha = alpha;
    input.dataWeightValidation = dataWeightValidation;
    input.iterations = iterations;
    input.radius = radius;
    input.vradius = vradius;
    input.optBand = optBand;
    input.tolerance = tolerance;
    input.grabcutIterations = grabcutIterations;
    input.dataWeightCandidate = dataWeightCandidate;
    input.curvatureWeightCandidate = curvatureWeightCandidate;
    input.curvatureWeightValidation = curvatureWeightValidation;
    input.nThreads = nThreads;
    input.neighborhoodSize = neighborhoodSize;

    std::ostringstream os;
    withNeighborhood(neighborhoodType, neighborhoodSize, [&](const auto& n) {
      ContourCorrection::graphSeg(input, n, os, callback);
    });
  }

  py::dict weights;
  weights["alpha"] = alpha;
  weights["data_weight_validation"] = dataWeightValidation;
  return weights;
}

py::dict readGrabCutObject(const std::string& path) {
  const IO::Seed::GrabCutObject gco = IO::Seed::read(path);
  if (gco.inputImage.empty() || gco.seeds.empty())
    throw std::invalid_argument("Not a grabcut object: " + path);
  py::dict result;
  result["image"] = toArray(gco.inputImage);
  result["seeds"] = toArray(gco.seeds);
  return result;
}

py::tuple color(const cv::Vec3b& c) { return py::make_tuple(c[0], c[1], c[2]); }
}  // namespace

PYBIND11_MODULE(_native, m) {
  m.doc() = "Shape evolution and segmentation algorithms of graph-flow.";

  py::list shapes;
  for (const auto& s : SHAPES) shapes.append(s);
  m.attr("SHAPES") = shapes;

  // Colors (BGR) of the labels in the seeds image
  m.attr("FOREGROUND_COLOR") = color(IO::Seed::FG_SEED_COLOR);
  m.attr("BACKGROUND_COLOR") = color(IO::Seed::BG_SEED_COLOR);
  m.attr("REGION_COLOR") = color(IO::Seed::PBFG_SEED_COLOR);

  m.def("shape_evolution", &shapeEvolution,
        "Evolves a shape. Calls on_iteration(iteration, energy, mask).",
        py::arg("shape"), py::arg("on_iteration"), py::kw_only(), py::arg("h"),
        py::arg("border"), py::arg("iterations"), py::arg("radius"),
        py::arg("vradius"), py::arg("alpha"), py::arg("beta"),
        py::arg("opt_band"), py::arg("tolerance"), py::arg("n_threads"),
        py::arg("neighborhood_size"), py::arg("neighborhood_type"));

  m.def("segmentation", &segmentation,
        "Segments a BGR image. Calls on_iteration(iteration, energy, mask) and "
        "returns the weights in use at validation.",
        py::arg("image"), py::arg("seeds"), py::arg("on_iteration"),
        py::kw_only(), py::arg("iterations"), py::arg("radius"),
        py::arg("vradius"), py::arg("alpha"), py::arg("opt_band"),
        py::arg("tolerance"), py::arg("grabcut_iterations"),
        py::arg("data_weight_candidate"), py::arg("data_weight_validation"),
        py::arg("curvature_weight_candidate"),
        py::arg("curvature_weight_validation"),
        py::arg("validation_weight_mode"), py::arg("n_threads"),
        py::arg("neighborhood_size"), py::arg("neighborhood_type"),
        // Initial state of OpenCV's generator, as in the command line
        py::arg("rng_state") = 0xffffffffULL);

  m.def("read_grabcut_object", &readGrabCutObject, py::arg("path"));
}
